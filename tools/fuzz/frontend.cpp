// Mutates the .nl files of a corpus and runs the front end of the compiler on each result, in this process.
// The input being run is kept in <work>/current.nl, so it survives any crash or sanitizer report.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#include "loader.hpp"
#include "monomorph.hpp"
#include "mutate.hpp"
#include "pathutil.hpp"
#include "sema.hpp"

namespace
{

constexpr int SecondsPerInput = 10;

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
