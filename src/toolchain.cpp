#include "toolchain.hpp"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>

#include "pathutil.hpp"

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace
{

const char *runtimeSource =
#include "runtime_source.inc"
    ;

// The command line in the encoding the C library expects: UTF-16 on Windows, so Cyrillic paths survive.
using Native = fs::path::string_type;

Native native(const std::string &utf8)
{
    return pathFromUtf8(utf8).native();
}

#ifdef _WIN32
const char *cCompiler = "gcc";
const std::vector<std::string> libraries; // MinGW's C library already contains the math functions
// The IR carries no target triple. Windows needs the MinGW one so the object links with MinGW's gcc.
// -Wno-override-module: clang gives triple-less IR the host triple first, then warns when --target replaces it.
const std::vector<std::string> irFlags = {"-Wno-override-module", "--target=x86_64-w64-windows-gnu"};

// The spawned program splits its command line by the C runtime rules: backslashes are literal unless before a quote.
std::wstring argument(const std::wstring &text)
{
    std::wstring result = L"\"";
    size_t backslashes = 0;
    for (wchar_t c : text)
    {
        if (c == L'"')
            result.append(backslashes + 1, L'\\');
        backslashes = c == L'\\' ? backslashes + 1 : 0;
        result += c;
    }
    result.append(backslashes, L'\\');
    return result + L"\"";
}

// Without a shell: cmd.exe would expand %NAME% and interpret & and ^ in the program's arguments.
int run(const fs::path &exe, const std::vector<std::string> &args)
{
    std::vector<std::wstring> texts = {argument(exe.native())};
    for (const std::string &arg : args)
        texts.push_back(argument(native(arg)));
    std::vector<const wchar_t *> argv;
    for (const std::wstring &text : texts)
        argv.push_back(text.c_str());
    argv.push_back(nullptr);
    intptr_t status = _wspawnv(_P_WAIT, exe.c_str(), argv.data());
    return static_cast<int>(status);
}

// Only PATH is searched. cmd.exe and CreateProcess also look in the current directory, where anyone's file may lie.
fs::path findProgram(const wchar_t *name)
{
    const wchar_t *path = _wgetenv(L"PATH");
    wchar_t found[MAX_PATH];
    DWORD size = path ? SearchPathW(path, name, nullptr, MAX_PATH, found, nullptr) : 0;
    if (size > 0 && size < MAX_PATH)
        return found;
    fs::path installed = fs::path(L"C:\\Program Files\\LLVM\\bin") / name;
    return fs::exists(installed) ? installed : fs::path();
}

bool compile(const fs::path &dir, const char *compiler, const std::vector<std::string> &args)
{
    fs::path previous = fs::current_path();
    if (_wchdir(dir.c_str()) != 0)
        return false;
    fs::path program = findProgram((native(compiler) + L".exe").c_str());
    bool ok = !program.empty() && run(program, args) == 0;
    return _wchdir(previous.c_str()) == 0 && ok;
}

std::string extraCFlags()
{
    const wchar_t *flags = _wgetenv(L"NL_CFLAGS");
    return flags ? utf8Of(flags) : "";
}
#else
const char *cCompiler = "cc";
const std::vector<std::string> libraries = {"-lm"}; // extern functions from std/math live in libm
const std::vector<std::string> irFlags = {"-Wno-override-module", "-fPIC"};

int shell(const Native &command)
{
    int status = std::system(command.c_str());
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

std::string argument(const std::string &text)
{
    std::string result = "'";
    for (char c : text)
        result += c == '\'' ? std::string("'\\''") : std::string(1, c);
    return result + "'";
}

int run(const fs::path &exe, const std::vector<std::string> &args)
{
    std::string command = argument(exe.native());
    for (const std::string &arg : args)
        command += " " + argument(arg);
    return shell(command);
}

bool compile(const fs::path &dir, const char *compiler, const std::vector<std::string> &args)
{
    std::string command = "cd " + argument(dir.native()) + " && " + argument(compiler);
    for (const std::string &arg : args)
        command += " " + argument(arg);
    return shell(command) == 0;
}

std::string extraCFlags()
{
    const char *flags = std::getenv("NL_CFLAGS");
    return flags ? flags : "";
}
#endif

// A file name that every C compiler accepts whatever code page it runs in.
std::string asciiOnly(const std::string &name)
{
    std::string result;
    for (unsigned char c : name)
        result += c < 128 && (std::isalnum(c) || c == '_' || c == '-') ? static_cast<char>(c) : '_';
    return result.empty() ? "program" : result;
}

// The directory for build files. When the system one has non-ASCII characters (a Cyrillic user name), its short 8.3
// form is used and also exported as TEMP, because gcc makes its own temporary files there with the ANSI API.
fs::path buildDirectory()
{
    fs::path dir = fs::temp_directory_path();
#ifdef _WIN32
    auto plain = [](const fs::path &p)
    {
        for (wchar_t c : p.native())
            if (c > 127)
                return false;
        return true;
    };
    if (plain(dir))
        return dir;
    wchar_t shortName[MAX_PATH];
    DWORD size = GetShortPathNameW(dir.c_str(), shortName, MAX_PATH);
    if (size > 0 && size < MAX_PATH)
    {
        fs::path shorter(shortName);
        if (plain(shorter))
        {
            _wputenv_s(L"TEMP", shortName);
            _wputenv_s(L"TMP", shortName);
            return shorter;
        }
    }
#endif
    return dir;
}

} // namespace

// A new directory that others cannot guess or enter: anyone may put files and links in the shared one around it.
TemporaryDirectory::TemporaryDirectory()
{
    fs::path base = fs::absolute(buildDirectory());
#ifdef _WIN32
    std::random_device random;
    do
        path_ = base / ("nickel_" + std::to_string(random()) + std::to_string(random()));
    while (!fs::create_directory(path_));
#else
    std::string pattern = (base / "nickel_XXXXXX").native();
    if (!mkdtemp(pattern.data()))
        throw fs::filesystem_error("cannot create a temporary directory", base,
                                   std::error_code(errno, std::generic_category()));
    path_ = pattern;
#endif
}

TemporaryDirectory::~TemporaryDirectory()
{
    std::error_code ignored;
    fs::remove_all(path_, ignored);
}

fs::path TemporaryDirectory::executable(const std::string &name) const
{
#ifdef _WIN32
    return path_ / ("nickel_" + asciiOnly(name) + ".exe");
#else
    return path_ / ("nickel_" + asciiOnly(name));
#endif
}

// Builds in a temporary directory under plain ASCII names and moves the result into place. clang and gcc on
// Windows read their arguments in the ANSI code page, so a Cyrillic folder or user name would break them; the build
// commands run with that directory as the working directory and mention only ASCII file names.
bool buildExecutable(const std::string &ir, const fs::path &exe, const std::string &level)
{
    TemporaryDirectory dir;
#ifdef _WIN32
    const std::string built = "program.exe";
#else
    const std::string built = "program";
#endif
    std::ofstream(dir.path() / "program.ll", std::ios::binary) << ir;
    std::ofstream(dir.path() / "rt.c", std::ios::binary) << runtimeSource;

    std::vector<std::string> translate = irFlags;
    translate.insert(translate.end(), {level, "-c", "program.ll", "-o", "program.o"});
    std::vector<std::string> link = {level, "program.o", "rt.c", "-o", built};
    link.insert(link.end(), libraries.begin(), libraries.end());
    // NL_CFLAGS adds flags, separated by spaces, to the C compiler that builds the runtime; the CI sanitizer job uses it.
    std::istringstream extra(extraCFlags());
    for (std::string flag; extra >> flag;)
        link.push_back(flag);
    bool ok = compile(dir.path(), "clang", translate) && compile(dir.path(), cCompiler, link);

    if (ok)
    {
        std::error_code failed;
        fs::remove(exe, failed); // copy_file fails with "File exists" on MinGW even with overwrite_existing
        fs::copy_file(dir.path() / built, exe, failed);
        ok = !failed;
    }
    if (!ok)
        std::cerr << "error: building the executable failed (needs clang and a C compiler in PATH)\n";
    return ok;
}

int runExecutable(const fs::path &exe, const std::vector<std::string> &args)
{
    return run(exe, args);
}
