// Mutates the .nl files of a corpus and runs the front end of the compiler on each result, in this process.
// The input being run is kept in <work>/current.nl, so it survives any crash or sanitizer report.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "lexer.hpp"
#include "loader.hpp"
#include "monomorph.hpp"
#include "pathutil.hpp"
#include "sema.hpp"

namespace fs = std::filesystem;

namespace
{

constexpr int SecondsPerInput = 10;

struct Seed
{
    fs::path path;
    std::string text;
};

// The standard distributions differ between libraries, so only the raw engine output is used.
struct Random
{
    std::mt19937_64 engine;
    size_t below(size_t n) { return n ? engine() % n : 0; }
};

struct Nesting
{
    const char *open;
    const char *close;
};

const Nesting nestings[] = {
    {"(", ")"},          {"[", "]"},           {"{", "}"},          {"if (true) {", "}"},  {"while (true) {", "}"},
    {"-", ""},           {"!", ""},            {"", " + 1"},        {"", ".a"},            {"", ".a()"},
    {"", "()"},          {"", "[0]"},          {"", "[]"},          {"", "?"},             {"a = ", ""},
    {"a ?? ", ""},       {"`${", "}`"},        {"func(", ")"},      {"func() -> ", ""},    {"Box<", ">"},
    {"(x) => ", ""},     {"f(", ")"},          {"new A(", ")"},     {"A { a: ", " }"},     {"(func() -> ", ")"},
    {"try {", "} finally {}"},                 {"for (;;) {", "}"}, {"a < ", ""},          {"", " < b >"},
    {"switch (1) { case 1: ", " }"},           {"switch (1) { case 1: {", "} }"},          {"if (true) {} else {", "}"},
};

struct Span
{
    size_t begin, end;
};

std::vector<Span> tokenSpans(const std::string &text)
{
    std::vector<Span> spans;
    for (const Token &token : tokenize(text))
        if (token.begin < token.end && token.end <= text.size())
            spans.push_back({token.begin, token.end});
    return spans;
}

std::vector<Span> lineSpans(const std::string &text)
{
    std::vector<Span> spans;
    for (size_t at = 0; at < text.size();)
    {
        size_t end = text.find('\n', at);
        end = end == std::string::npos ? text.size() : end + 1;
        spans.push_back({at, end});
        at = end;
    }
    return spans;
}

std::string slice(const std::string &text, Span span) { return text.substr(span.begin, span.end - span.begin); }

// Replaces a name, literal or type with another one of the text, so that the result usually still parses.
void exchange(std::string &text, const std::string &other, Random &random)
{
    auto group = [](TokenKind kind)
    {
        if (kind >= TokenKind::TypeInt && kind <= TokenKind::TypeVoid)
            return TokenKind::Identifier;
        if (kind >= TokenKind::IntLiteral && kind <= TokenKind::CharLiteral)
            return TokenKind::IntLiteral;
        if (kind >= TokenKind::Plus && kind <= TokenKind::Bang)
            return TokenKind::Plus;
        return kind;
    };
    const std::string &from = random.below(4) ? text : other;
    std::vector<Token> tokens = tokenize(text), pool = tokenize(from);
    for (int attempt = 0; attempt < 8 && !tokens.empty() && !pool.empty(); ++attempt)
    {
        const Token &target = tokens[random.below(tokens.size())];
        const Token &source = pool[random.below(pool.size())];
        if (group(target.kind) != group(source.kind) || target.end > text.size() || source.end > from.size() ||
            target.begin >= target.end || source.begin >= source.end)
            continue;
        std::string replacement = from.substr(source.begin, source.end - source.begin);
        text.replace(target.begin, target.end - target.begin, replacement);
        return;
    }
}

void mutate(std::string &text, const std::vector<Seed> &seeds, Random &random)
{
    const std::string &other = seeds[random.below(seeds.size())].text;
    size_t at = random.below(text.size() + 1);
    size_t length = 1 + random.below(random.below(8) ? 8 : 200);
    if (random.below(2))
        return exchange(text, other, random);
    switch (random.below(16))
    {
    case 0:
        if (at < text.size())
            text[at] ^= static_cast<char>(1 << random.below(8));
        break;
    case 1:
        text.erase(at, length);
        break;
    case 2:
        text.insert(at, text.substr(at, length));
        break;
    case 3:
        text.insert(at, other.substr(random.below(other.size() + 1), length));
        break;
    case 4:
        text.resize(at);
        break;
    case 5:
        for (size_t i = 0; i < length; ++i)
            text.insert(text.begin() + at, static_cast<char>(random.below(256)));
        break;
    case 6:
    {
        static const char *const bad[] = {"\x80", "\xC0", "\xC0\xAF", "\xE2\x82", "\xED\xA0\x80", "\xF4\x90\x80\x80",
                                          "\xFF", "\xF0", "\xEF\xBB\xBF", "\\", "\\u{", "`", "\"", "'", "/*", "${"};
        text.insert(at, bad[random.below(std::size(bad))]);
        break;
    }
    case 7:
    {
        std::vector<Span> lines = lineSpans(text);
        if (lines.empty())
            break;
        Span line = lines[random.below(lines.size())];
        if (random.below(2))
            text.erase(line.begin, line.end - line.begin);
        else
            text.insert(lines[random.below(lines.size())].begin, slice(text, line));
        break;
    }
    case 8:
    {
        std::vector<Span> lines = lineSpans(other), here = lineSpans(text);
        if (!lines.empty())
            text.insert(here.empty() ? 0 : here[random.below(here.size())].begin,
                        slice(other, lines[random.below(lines.size())]));
        break;
    }
    case 9:
    case 10:
    case 11:
    case 12:
    {
        std::vector<Span> spans = tokenSpans(text), others = tokenSpans(other);
        if (spans.empty())
            break;
        Span token = spans[random.below(spans.size())];
        size_t kind = random.below(4);
        if (kind == 0 && !others.empty())
            text.replace(token.begin, token.end - token.begin, slice(other, others[random.below(others.size())]));
        else if (kind == 1)
            text.erase(token.begin, token.end - token.begin);
        else
        {
            Span second = spans[random.below(spans.size())];
            std::string a = slice(text, token), b = slice(text, second);
            if (kind == 2)
                text.insert(token.begin, b + " ");
            else
            {
                if (second.begin < token.begin)
                {
                    std::swap(token, second);
                    std::swap(a, b);
                }
                if (token.end > second.begin)
                    break;
                text.replace(second.begin, second.end - second.begin, a);
                text.replace(token.begin, token.end - token.begin, b);
            }
        }
        break;
    }
    default:
    {
        std::vector<Span> spans = tokenSpans(text);
        if (!spans.empty())
        {
            Span token = spans[random.below(spans.size())];
            at = random.below(2) ? token.begin : token.end;
        }
        const Nesting &nesting = nestings[random.below(std::size(nestings))];
        size_t depth = 1 + random.below(random.below(4) ? 40 : 60000);
        std::string open, close;
        for (size_t i = 0; i < depth && open.size() + close.size() < 500000; ++i)
        {
            open += nesting.open;
            close += nesting.close;
        }
        // Either around the following token, or both sides in one place.
        size_t after = at;
        for (const Span &span : spans)
            if (span.begin == at)
                after = span.end;
        text.insert(after, close);
        text.insert(at, open);
    }
    }
    if (text.size() > 1000000)
        text.resize(1000000);
}

std::string readFile(const fs::path &path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

void writeFile(const fs::path &path, const std::string &text)
{
    std::ofstream(path, std::ios::binary | std::ios::trunc) << text;
}

std::vector<Seed> readCorpus(const fs::path &root)
{
    std::vector<Seed> seeds;
    for (const fs::directory_entry &entry : fs::recursive_directory_iterator(root))
        if (entry.is_regular_file() && entry.path().extension() == ".nl")
            seeds.push_back({entry.path(), readFile(entry.path())});
    std::sort(seeds.begin(), seeds.end(),
              [](const Seed &a, const Seed &b) { return a.path.generic_u8string() < b.path.generic_u8string(); });
    return seeds;
}

struct Reached
{
    size_t sema = 0, clean = 0;
};

void check(const std::string &path, const std::string &source, Reached &reached)
{
    LoadResult loaded = loadProject(path, source);
    if (!loaded.errors.empty())
        return;
    ++reached.sema;
    if (analyze(loaded.project).empty() && monomorphize(loaded.project).empty())
        ++reached.clean;
}

} // namespace

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        std::fputs("usage: fuzz_frontend <corpus> <work folder> [--seed N] [--start N] [--count N]\n", stderr);
        return 2;
    }
    uint64_t seed = 1, start = 0, count = 1000;
    for (int i = 3; i + 1 < argc; i += 2)
    {
        std::string name = argv[i];
        uint64_t value = std::strtoull(argv[i + 1], nullptr, 10);
        (name == "--seed" ? seed : name == "--start" ? start : count) = value;
    }
    std::vector<Seed> seeds = readCorpus(argv[1]);
    if (seeds.empty())
    {
        std::fputs("no .nl files in the corpus\n", stderr);
        return 2;
    }
    fs::path work = argv[2];
    fs::create_directories(work);

    std::atomic<uint64_t> current{start};
    std::atomic<bool> done{false};
    std::thread watchdog(
        [&]
        {
            uint64_t seen = current;
            auto since = std::chrono::steady_clock::now();
            while (!done)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                if (current != seen)
                {
                    seen = current;
                    since = std::chrono::steady_clock::now();
                }
                else if (std::chrono::steady_clock::now() - since > std::chrono::seconds(SecondsPerInput))
                {
                    std::fprintf(stderr, "input %llu runs for more than %d seconds\n",
                                 static_cast<unsigned long long>(seen), SecondsPerInput);
                    std::_Exit(1);
                }
            }
        });

    Reached reached;
    for (uint64_t index = start; index < start + count; ++index)
    {
        current = index;
        Random random{std::mt19937_64(seed * 0x9E3779B97F4A7C15ULL + index)};
        const Seed &original = seeds[random.below(seeds.size())];
        std::string text = original.text;
        for (size_t n = 1 + random.below(random.below(4) ? 2 : 8); n > 0; --n)
            mutate(text, seeds, random);
        std::string path = utf8Of(original.path);
        writeFile(work / "current.nl", text);
        writeFile(work / "current.txt", "seed " + std::to_string(seed) + " start " + std::to_string(index) + " from " +
                                            path + "\n");
        check(path, text, reached);
    }
    done = true;
    watchdog.join();
    std::printf("%llu inputs from seed %llu: %zu reached the checker, %zu passed it\n",
                static_cast<unsigned long long>(count), static_cast<unsigned long long>(seed), reached.sema,
                reached.clean);
}
