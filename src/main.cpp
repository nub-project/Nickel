#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unordered_map>

#include "codegen.hpp"
#include "lexer.hpp"
#include "loader.hpp"
#include "monomorph.hpp"
#include "parser.hpp"
#include "pathutil.hpp"
#include "sema.hpp"
#include "toolchain.hpp"

using Sources = std::unordered_map<std::string, std::string>;

// The source line and a caret under the column, which the lexer counts in characters.
static void printExcerpt(const std::string &source, int line, int col)
{
    size_t start = 0;
    for (int i = 1; i < line && start < source.size(); ++i)
    {
        size_t end = source.find('\n', start);
        start = end == std::string::npos ? source.size() : end + 1;
    }
    std::string text = source.substr(start, source.find('\n', start) - start);
    if (!text.empty() && text.back() == '\r')
        text.pop_back();

    std::string shown, padding;
    int column = 1;
    for (unsigned char c : text)
    {
        bool startsCharacter = (c & 0xC0) != 0x80;
        if (c == '\t')
            shown += "    ";
        else
            shown += static_cast<char>(c);
        if (startsCharacter && column++ < col)
            padding += c == '\t' ? "    " : " ";
    }
    if (column < col)
        padding.append(col - column, ' ');
    std::cerr << shown << '\n' << padding << "^\n";
}

// A null sources keeps each diagnostic on one line.
static int report(const std::string &file, const std::vector<Diagnostic> &errors, const Sources *sources)
{
    for (const Diagnostic &d : errors)
    {
        if (d.line == 0)
        {
            std::cerr << d.message << '\n';
            continue;
        }
        const std::string &name = d.file.empty() ? file : d.file;
        std::cerr << name << ':' << d.line << ':' << d.col << ": error: " << d.message << '\n';
        if (!sources)
            continue;
        auto source = sources->find(name);
        if (source != sources->end())
            printExcerpt(source->second, d.line, d.col);
    }
    return 1;
}

static const char *helpText = "Usage: nickel <file.nl> [option]\n"
                              "       nickel <file.nl> -o <exe>\n"
                              "       nickel <file.nl> -- <argument>...\n"
                              "\n"
                              "  (none)       build, run and delete the executable\n"
                              "  -- <args>    pass the rest of the line to the program\n"
                              "  -o <exe>     build an executable and do not run it\n"
                              "  --check      check names and types\n"
                              "  --emit-ir    print LLVM IR\n"
                              "  -h, --help   print this help\n"
                              "  -V, --version  print the version\n";

static int usageError(const std::string &reason)
{
    std::cerr << "nickel: " << reason << "; try nickel --help\n";
    return 2;
}

struct Options
{
    std::string path;
    std::string flag;
    std::string output;
    std::vector<std::string> programArgs;
    bool plainDiagnostics = false;
};

// Returns -1 when the options are valid and compilation should go on, otherwise the exit code.
static int parseArguments(const std::vector<std::string> &args, Options &options)
{
    if (args.size() < 2)
        return usageError("no input file");
    for (size_t i = 1; i < args.size(); ++i)
    {
        const std::string &arg = args[i];
        if (arg == "--")
        {
            if (options.path.empty())
                return usageError("-- must come after the input file");
            if (!options.flag.empty() || !options.output.empty())
                return usageError("-- cannot be used with another option");
            options.programArgs.assign(args.begin() + i + 1, args.end());
            break;
        }
        if (arg == "-h" || arg == "--help")
        {
            std::cout << helpText;
            return 0;
        }
        if (arg == "--version" || arg == "-V")
        {
            std::cout << "nickel " NICKEL_VERSION "\n";
            return 0;
        }
        if (arg == "-o")
        {
            if (options.path.empty())
                return usageError("-o must come after the input file");
            if (i + 1 >= args.size())
                return usageError("-o needs an output file");
            if (!options.flag.empty() || !options.output.empty())
                return usageError("only one option can be used");
            options.output = args[++i];
        }
        else if (arg == "--check" || arg == "--emit-ir" || arg == "--dump-tokens" || arg == "--dump-ast")
        {
            if (options.path.empty())
                return usageError(arg + " must come after the input file");
            if (!options.flag.empty() || !options.output.empty())
                return usageError("only one option can be used");
            options.flag = arg;
        }
        else if (arg == "--plain-diagnostics")
            options.plainDiagnostics = true;
        else if (arg.size() > 1 && arg[0] == '-')
            return usageError("unknown option " + arg);
        else if (!options.path.empty())
            return usageError("unexpected argument " + arg);
        else
            options.path = arg;
    }
    if (options.path.empty())
        return usageError("no input file");
    return -1;
}

#ifdef _WIN32
#include <windows.h>

// The narrow argv is in the ANSI code page, which cannot hold Cyrillic; ask for the UTF-16 command line instead.
static std::vector<std::string> commandLine()
{
    int count = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &count);
    std::vector<std::string> args;
    for (int i = 0; i < count; ++i)
    {
        int size = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, nullptr, 0, nullptr, nullptr);
        std::string text(size > 0 ? size - 1 : 0, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, text.data(), size, nullptr, nullptr);
        args.push_back(text);
    }
    LocalFree(wide);
    return args;
}
#else
static std::vector<std::string> commandLine(int argc, char *argv[])
{
    return std::vector<std::string>(argv, argv + argc);
}
#endif

int main(int argc, char *argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    std::vector<std::string> args = commandLine();
    (void)argc;
    (void)argv;
#else
    std::vector<std::string> args = commandLine(argc, argv);
#endif
    Options options;
    int status = parseArguments(args, options);
    if (status >= 0)
        return status;
    const std::string &path = options.path;
    const std::string &flag = options.flag;
    bool toFile = !options.output.empty();

    if (flag == "--dump-tokens" || flag == "--dump-ast")
    {
        std::ifstream file(pathFromUtf8(path), std::ios::binary);
        if (!file)
        {
            std::cerr << "Cannot open " << path << "\n";
            return 1;
        }
        std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        Sources sources{{path, source}};
        const Sources *excerpts = options.plainDiagnostics ? nullptr : &sources;
        std::vector<Token> tokens = tokenize(source);
        std::vector<Diagnostic> lexErrors;
        for (const Token &token : tokens)
        {
            if (flag == "--dump-tokens")
                std::cout << token.line << ':' << token.col << ' ' << kindName(token.kind) << ' ' << token.text << '\n';
            if (token.kind == TokenKind::Error)
                lexErrors.push_back({token.line, token.col, token.text, ""});
        }
        if (!lexErrors.empty())
            return report(path, lexErrors, excerpts);
        if (flag == "--dump-tokens")
            return 0;

        ParseResult result = parse(tokens);
        if (!result.errors.empty())
            return report(path, result.errors, excerpts);
        dump(result.program, std::cout);
        return 0;
    }

    LoadResult loaded = loadProject(path);
    const Sources *excerpts = options.plainDiagnostics ? nullptr : &loaded.sources;
    if (!loaded.errors.empty())
        return report(path, loaded.errors, excerpts);
    std::vector<Diagnostic> semaErrors = analyze(loaded.project);
    if (!semaErrors.empty())
        return report(path, semaErrors, excerpts);
    semaErrors = monomorphize(loaded.project);
    if (!semaErrors.empty())
        return report(path, semaErrors, excerpts);
    if (flag == "--check")
        return 0;

    std::string ir = generate(loaded.project);
    if (flag == "--emit-ir")
    {
        std::cout << ir;
        return 0;
    }

    std::filesystem::path exe =
        toFile ? pathFromUtf8(options.output) : temporaryExecutable(utf8Of(pathFromUtf8(path).stem()));
    if (!buildExecutable(ir, exe))
        return 1;
    if (toFile)
        return 0;

    int exitCode = runExecutable(exe, options.programArgs);
    std::error_code ignored;
    std::filesystem::remove(exe, ignored);
    return exitCode;
}
