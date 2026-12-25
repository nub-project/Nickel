#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unordered_map>

#include "codegen.hpp"
#include "editorconfig.hpp"
#include "format.hpp"
#include "lexer.hpp"
#include "loader.hpp"
#include "lsp.hpp"
#include "monomorph.hpp"
#include "parser.hpp"
#include "pathutil.hpp"
#include "sema.hpp"
#include "toolchain.hpp"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

using Sources = std::unordered_map<std::string, std::string>;

// Control characters in a file or its name must not reach the terminal as commands. One for one, so the caret stays.
static std::string printable(const std::string &text)
{
    std::string result;
    for (size_t i = 0; i < text.size(); ++i)
    {
        unsigned char c = text[i];
        // U+0080 to U+009F, which some terminals obey too.
        if (c == 0xC2 && i + 1 < text.size() && (static_cast<unsigned char>(text[i + 1]) & 0xE0) == 0x80)
        {
            result += '?';
            ++i;
        }
        else
            result += (c < 32 && c != '\t') || c == 127 ? '?' : text[i];
    }
    return result;
}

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
    std::cerr << printable(shown) << '\n' << padding << "^\n";
}

// A null sources keeps each diagnostic on one line.
static int report(const std::string &file, const std::vector<Diagnostic> &errors, const Sources *sources)
{
    // Each excerpt repeats its line, so one long line of bad characters would print gigabytes.
    constexpr size_t shownErrors = 100;
    for (size_t i = 0; i < errors.size(); ++i)
    {
        if (i == shownErrors)
        {
            std::cerr << "... and " << errors.size() - shownErrors << " more errors\n";
            break;
        }
        const Diagnostic &d = errors[i];
        if (d.line == 0)
        {
            std::cerr << printable(d.message) << '\n';
            continue;
        }
        const std::string &name = d.file.empty() ? file : d.file;
        std::cerr << printable(name) << ':' << d.line << ':' << d.col << ": error: " << printable(d.message) << '\n';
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
                              "       nickel format [option] <file-or-folder>...\n"
                              "       nickel test [option] [<file-or-folder>...]\n"
                              "       nickel lsp\n"
                              "\n"
                              "  (none)       build, run and delete the executable\n"
                              "  -- <args>    pass the rest of the line to the program\n"
                              "  -o <exe>     build an executable and do not run it\n"
                              "  -O0 ... -O3  optimization level, -O2 by default; also with test\n"
                              "  --check      check names and types\n"
                              "  --emit-ir    print LLVM IR\n"
                              "  -h, --help   print this help\n"
                              "  -V, --version  print the version\n"
                              "\n"
                              "  format <paths>  rewrite .nl files in the standard layout; folders are searched\n"
                              "    --check    list the files that would change and exit with 1\n"
                              "    --stdout   print the formatted file instead of rewriting it\n"
                              "    -          format standard input to standard output\n"
                              "\n"
                              "  test [<paths>]  run the tests of *.test.nl files; folders are searched,\n"
                              "                  the current one when no path is given\n"
                              "    --filter <text>  run only the tests whose name contains the text\n"
                              "\n"
                              "  lsp             language server for editors, on standard input and output\n";

static int usageError(const std::string &reason)
{
    std::cerr << "nickel: " << printable(reason) << "; try nickel --help\n";
    return 2;
}

static std::vector<Diagnostic> lexicalErrors(const std::vector<Token> &tokens)
{
    std::vector<Diagnostic> errors;
    for (const Token &token : tokens)
        if (token.kind == TokenKind::Error)
            errors.push_back({token.line, token.col, token.text, ""});
    return errors;
}

static bool readAll(std::istream &in, std::string &text)
{
    text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return !in.bad();
}

struct FormatRun
{
    bool check = false;
    bool toStdout = false;
    bool plainDiagnostics = false;
    bool wouldChange = false;
    bool failed = false;

    void file(const std::string &name, const std::filesystem::path &path, bool standardInput)
    {
        std::string source;
        std::ifstream in;
        if (!standardInput)
            in.open(path, std::ios::binary);
        if ((!standardInput && !in) || !readAll(standardInput ? std::cin : in, source))
        {
            std::cerr << "Cannot open " << printable(name) << "\n";
            failed = true;
            return;
        }
        in.close();

        std::vector<Token> tokens = tokenize(source);
        std::vector<Diagnostic> errors = lexicalErrors(tokens);
        if (errors.empty())
            errors = parse(tokens).errors;
        if (!errors.empty())
        {
            Sources sources{{name, source}};
            report(name, errors, plainDiagnostics ? nullptr : &sources);
            failed = true;
            return;
        }

        std::string result = ::format(source, editorConfigOptions(path));
        if (check)
        {
            if (result != source)
            {
                std::cout << printable(name) << '\n';
                wouldChange = true;
            }
        }
        else if (toStdout)
            std::cout << result;
        else if (result != source)
        {
            std::ofstream out(path, std::ios::binary);
            out << result;
            out.close();
            if (!out)
            {
                std::cerr << "Cannot write " << printable(name) << "\n";
                failed = true;
            }
        }
    }
};

static std::vector<std::filesystem::path> sourceFiles(const std::filesystem::path &folder)
{
    std::vector<std::filesystem::path> files;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(
             folder, std::filesystem::directory_options::skip_permission_denied))
    {
        std::error_code broken; // a link that leads to itself
        if (entry.is_regular_file(broken) && entry.path().extension() == ".nl")
            files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    return files;
}

// `args` starts with the program name and "format".
static int runFormat(const std::vector<std::string> &args)
{
    FormatRun run;
    std::vector<std::string> paths;
    for (size_t i = 2; i < args.size(); ++i)
    {
        const std::string &arg = args[i];
        if (arg == "-h" || arg == "--help")
        {
            std::cout << helpText;
            return 0;
        }
        if (arg == "--check")
            run.check = true;
        else if (arg == "--stdout")
            run.toStdout = true;
        else if (arg == "--plain-diagnostics")
            run.plainDiagnostics = true;
        else if (arg.size() > 1 && arg[0] == '-')
            return usageError("unknown option " + arg);
        else
            paths.push_back(arg);
    }
    if (paths.empty())
        return usageError("no input file");
    if (run.check && run.toStdout)
        return usageError("only one option can be used");

    bool standardInput = std::find(paths.begin(), paths.end(), "-") != paths.end();
    if (standardInput && paths.size() > 1)
        return usageError("- cannot be used with other paths");
    if (run.toStdout && (paths.size() > 1 || std::filesystem::is_directory(pathFromUtf8(paths[0]))))
        return usageError("--stdout needs exactly one file");
    for (const std::string &path : paths)
        if (path != "-" && !std::filesystem::exists(pathFromUtf8(path)))
            return usageError("no such file or folder " + path);

#ifdef _WIN32
    // Text mode would change the line endings that the formatter chose.
    if (standardInput)
        _setmode(_fileno(stdin), _O_BINARY);
    if (standardInput || run.toStdout)
        _setmode(_fileno(stdout), _O_BINARY);
#endif
    run.toStdout |= standardInput;

    if (standardInput)
        run.file("-", "stdin.nl", true); // .editorconfig applies as to a file in the current folder
    else
        for (const std::string &path : paths)
        {
            std::filesystem::path given = pathFromUtf8(path);
            if (!std::filesystem::is_directory(given))
                run.file(path, given, false);
            else
                for (const std::filesystem::path &file : sourceFiles(given))
                    if (!std::filesystem::is_symlink(file)) // it may lead out of the folder
                        run.file(genericUtf8Of(file), file, false);
        }
    return run.failed || run.wouldChange ? 1 : 0;
}

// Loads and checks a program. On failure the diagnostics are already printed.
static bool compileFront(const std::string &path, bool plainDiagnostics, Project &project)
{
    LoadResult loaded = loadProject(path);
    std::vector<Diagnostic> errors = std::move(loaded.errors);
    if (errors.empty())
        errors = analyze(loaded.project);
    if (errors.empty())
        errors = monomorphize(loaded.project);
    if (!errors.empty())
    {
        report(path, errors, plainDiagnostics ? nullptr : &loaded.sources);
        return false;
    }
    project = std::move(loaded.project);
    return true;
}

static bool isOptimizationLevel(const std::string &arg)
{
    return arg == "-O0" || arg == "-O1" || arg == "-O2" || arg == "-O3";
}

struct TestCount
{
    std::string level = "-O2";
    int passed = 0;
    int failed = 0;

    void file(const std::string &path, const std::string &filter, bool plainDiagnostics)
    {
        Project project;
        if (!compileFront(path, plainDiagnostics, project))
            return fail(path, "does not compile");

        TestRun run;
        for (const Module &mod : project.modules)
            if (mod.isMain)
                for (const StmtPtr &item : mod.program.items)
                    if (auto *func = std::get_if<FuncDecl>(&item->node);
                        func && func->testName && func->testName->find(filter) != std::string::npos)
                        run.blocks.push_back(func);
        if (run.blocks.empty())
            return;

        TemporaryDirectory scratch;
        std::filesystem::path exe = scratch.executable(utf8Of(pathFromUtf8(path).stem()));
        std::filesystem::path results = exe;
        results += ".results";
        run.resultsPath = utf8Of(results);
        if (!buildExecutable(generate(project, &run), exe, level))
            return fail(path, "cannot be built");
        std::cout.flush();
        runExecutable(exe, {});

        std::string marks;
        std::ifstream in(results, std::ios::binary);
        if (in)
            readAll(in, marks);
        passed += static_cast<int>(std::count(marks.begin(), marks.end(), 'P'));
        failed += static_cast<int>(std::count(marks.begin(), marks.end(), 'F'));
        // A crash or exit() leaves the test that was running without a result.
        if (marks.size() < run.blocks.size())
            fail(*run.blocks[marks.size()]->testName, "the program ended before the test finished");
    }

    void fail(const std::string &name, const std::string &message)
    {
        std::cout << "FAIL " << printable(name) << ": " << message << '\n';
        ++failed;
    }
};

// `args` starts with the program name and "test".
static int runTests(const std::vector<std::string> &args)
{
    std::string filter;
    TestCount count;
    bool plainDiagnostics = false;
    std::vector<std::string> paths;
    for (size_t i = 2; i < args.size(); ++i)
    {
        const std::string &arg = args[i];
        if (arg == "-h" || arg == "--help")
        {
            std::cout << helpText;
            return 0;
        }
        if (arg == "--filter")
        {
            if (i + 1 >= args.size())
                return usageError("--filter needs a text");
            filter = args[++i];
        }
        else if (arg == "--plain-diagnostics")
            plainDiagnostics = true;
        else if (isOptimizationLevel(arg))
            count.level = arg;
        else if (arg.size() > 1 && arg[0] == '-')
            return usageError("unknown option " + arg);
        else
            paths.push_back(arg);
    }
    if (paths.empty())
        paths.push_back(".");

    std::vector<std::string> files;
    for (const std::string &path : paths)
    {
        std::filesystem::path given = pathFromUtf8(path);
        if (std::filesystem::is_directory(given))
        {
            for (const std::filesystem::path &file : sourceFiles(given))
                if (isTestFile(utf8Of(file)))
                    files.push_back(genericUtf8Of(file));
        }
        else if (!std::filesystem::exists(given))
            return usageError("no such file or folder " + path);
        else if (!isTestFile(path))
            return usageError(path + " is not a test file (*.test.nl)");
        else
            files.push_back(path);
    }

    for (const std::string &file : files)
        count.file(file, filter, plainDiagnostics);
    std::cout << count.passed << " passed, " << count.failed << " failed\n";
    return count.failed ? 1 : 0;
}

struct Options
{
    std::string path;
    std::string flag;
    std::string output;
    std::string level = "-O2";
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
        else if (isOptimizationLevel(arg))
            options.level = arg;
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

static int drive(const std::vector<std::string> &args)
{
    if (args.size() > 1 && args[1] == "format")
        return runFormat(args);
    if (args.size() > 1 && args[1] == "test")
        return runTests(args);
    if (args.size() > 1 && args[1] == "lsp")
    {
        // Editors may add arguments such as --stdio, which is the only transport there is.
#ifdef _WIN32
        _setmode(_fileno(stdin), _O_BINARY);
        _setmode(_fileno(stdout), _O_BINARY);
#endif
        return serveLsp(std::cin, std::cout);
    }
    Options options;
    int status = parseArguments(args, options);
    if (status >= 0)
        return status;
    const std::string &path = options.path;
    const std::string &flag = options.flag;
    bool toFile = !options.output.empty();
    if (flag.empty() && isTestFile(path))
        return usageError(path + " is a test file, run it with 'nickel test " + path + "'");

    if (flag == "--dump-tokens" || flag == "--dump-ast")
    {
        std::ifstream file(pathFromUtf8(path), std::ios::binary);
        if (!file)
        {
            std::cerr << "Cannot open " << printable(path) << "\n";
            return 1;
        }
        std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        Sources sources{{path, source}};
        const Sources *excerpts = options.plainDiagnostics ? nullptr : &sources;
        std::vector<Token> tokens = tokenize(source);
        if (flag == "--dump-tokens")
            for (const Token &token : tokens)
                std::cout << token.line << ':' << token.col << ' ' << kindName(token.kind) << ' ' << token.text << '\n';
        std::vector<Diagnostic> lexErrors = lexicalErrors(tokens);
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

    Project project;
    if (!compileFront(path, options.plainDiagnostics, project))
        return 1;
    if (flag == "--check")
        return 0;

    std::string ir = generate(project);
    if (flag == "--emit-ir")
    {
        std::cout << ir;
        return 0;
    }

    TemporaryDirectory scratch;
    std::filesystem::path exe =
        toFile ? pathFromUtf8(options.output) : scratch.executable(utf8Of(pathFromUtf8(path).stem()));
    if (!buildExecutable(ir, exe, options.level))
        return 1;
    if (toFile)
        return 0;

    return runExecutable(exe, options.programArgs);
}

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
    try
    {
        return drive(args);
    }
    catch (const std::exception &error) // the file system refusing a path, a missing temporary directory
    {
        std::cerr << "nickel: " << printable(error.what()) << '\n';
        return 1;
    }
}
