// Mutates the programs of a corpus, builds those that pass the checker with the real toolchain and runs each one, once
// normally and once under NL_GC_STRESS. A program may end normally, with a runtime error or not at all, but it must not
// die from a signal or a sanitizer report, and it must build.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#include "codegen.hpp"
#include "loader.hpp"
#include "monomorph.hpp"
#include "mutate.hpp"
#include "pathutil.hpp"
#include "sema.hpp"
#include "toolchain.hpp"

#ifdef _WIN32
#include <windows.h>
#else
#include <csignal>
#include <fcntl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace
{

constexpr int SecondsPerRun = 5;
[[maybe_unused]] constexpr size_t MemoryLimit = size_t{1} << 30;

struct Outcome
{
    bool timedOut = false;
    bool crashed = false;
    long long status = 0; // the exit code, or the signal or exception that ended the program
};

void setEnvironment(const char *name, const char *value)
{
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

#ifdef _WIN32
// The program runs in `folder` with no input, its output discarded and its error output kept in `errors`.
Outcome run(const fs::path &exe, const fs::path &folder, const fs::path &errors)
{
    SECURITY_ATTRIBUTES inherit{sizeof inherit, nullptr, TRUE};
    HANDLE null = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
                              OPEN_EXISTING, 0, nullptr);
    HANDLE log = CreateFileW(errors.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, 0, nullptr);
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = null;
    startup.hStdOutput = null;
    startup.hStdError = log;

    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_PROCESS_MEMORY | JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    limits.ProcessMemoryLimit = MemoryLimit;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits);

    Outcome outcome;
    PROCESS_INFORMATION process{};
    std::wstring command = L"\"" + exe.native() + L"\"";
    if (CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED, nullptr, folder.c_str(),
                       &startup, &process))
    {
        AssignProcessToJobObject(job, process.hProcess);
        ResumeThread(process.hThread);
        if (WaitForSingleObject(process.hProcess, SecondsPerRun * 1000) == WAIT_TIMEOUT)
        {
            outcome.timedOut = true;
            TerminateJobObject(job, 1);
            WaitForSingleObject(process.hProcess, INFINITE);
        }
        DWORD code = 0;
        GetExitCodeProcess(process.hProcess, &code);
        outcome.status = code;
        // NTSTATUS error codes, and a breakpoint. A small negative exit() of the program is not among them.
        outcome.crashed = !outcome.timedOut && ((code >= 0xC0000000 && code <= 0xC000FFFF) || code == 0x80000003);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    else
    {
        outcome.crashed = true;
        outcome.status = GetLastError();
    }
    CloseHandle(job);
    CloseHandle(log);
    CloseHandle(null);
    return outcome;
}
#else
Outcome run(const fs::path &exe, const fs::path &folder, const fs::path &errors)
{
    Outcome outcome;
    pid_t child = fork();
    if (child == 0)
    {
        int null = open("/dev/null", O_RDWR);
        int log = open(errors.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        dup2(null, 0);
        dup2(null, 1);
        dup2(log, 2);
#ifndef NICKEL_FUZZ_SANITIZERS
        // AddressSanitizer reserves far more address space than any limit; ASAN_OPTIONS limits its memory instead.
        rlimit memory{MemoryLimit, MemoryLimit};
        setrlimit(RLIMIT_AS, &memory);
#endif
        if (chdir(folder.c_str()) == 0)
            execl(exe.c_str(), exe.c_str(), static_cast<char *>(nullptr));
        _exit(127);
    }
    int status = 0;
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(SecondsPerRun);
    while (waitpid(child, &status, WNOHANG) == 0)
    {
        if (std::chrono::steady_clock::now() > end)
        {
            outcome.timedOut = true;
            kill(child, SIGKILL);
            waitpid(child, &status, 0);
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    outcome.crashed = !outcome.timedOut && WIFSIGNALED(status);
    outcome.status = WIFSIGNALED(status) ? WTERMSIG(status) : WEXITSTATUS(status);
    return outcome;
}
#endif

// Numbers at the edges of what the checks in compiled code and the runtime have to handle.
void useBoundary(std::string &text, Random &random)
{
    static const char *const numbers[] = {"0",     "1",          "(-1)",       "2",
                                          "63",    "64",         "1000",       "100000000",
                                          "65536", "4294967296", "1114112",    "0x8000000000000000",
                                          "(-0)",  "55296",      "2147483647", "9223372036854775807"};
    std::vector<Token> literals;
    for (const Token &token : tokenize(text))
        if (token.kind == TokenKind::IntLiteral && token.begin < token.end && token.end <= text.size())
            literals.push_back(token);
    if (literals.empty())
        return;
    const Token &target = literals[random.below(literals.size())];
    text.replace(target.begin, target.end - target.begin, numbers[random.below(std::size(numbers))]);
}

// A mutated C declaration would fail to link or crash for reasons that are not defects of Nickel.
bool declaresExtern(const Project &project)
{
    for (const Module &mod : project.modules)
        if (mod.isMain)
            for (const StmtPtr &item : mod.program.items)
                if (auto *func = std::get_if<FuncDecl>(&item->node); func && func->isExtern)
                    return true;
    return false;
}

} // namespace

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        std::fputs("usage: fuzz_programs <corpus> <work folder> [--seed N] [--start N] [--count N]\n", stderr);
        return 2;
    }
    uint64_t seed = 1, start = 0, count = 100;
    for (int i = 3; i + 1 < argc; i += 2)
    {
        std::string name = argv[i];
        uint64_t value = std::strtoull(argv[i + 1], nullptr, 10);
        (name == "--seed" ? seed : name == "--start" ? start : count) = value;
    }
    std::vector<Seed> seeds = readCorpus(fs::absolute(argv[1]));
    if (seeds.empty())
    {
        std::fputs("no .nl files in the corpus\n", stderr);
        return 2;
    }
    fs::path work = fs::absolute(argv[2]);
    fs::path scratch = work / "scratch";
    fs::create_directories(scratch);
    fs::path errors = work / "stderr.txt";

#ifdef _WIN32
    // A crashing program must end at once instead of waiting for someone to close a dialog.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
    // A mutated program may allocate without end; it has to get `out of memory` before MemoryLimit stops the process,
    // which leaves room for AddressSanitizer's own overhead.
    setEnvironment("NL_HEAP_LIMIT", "134217728");
    // Without sanitizers the flags still make undefined behaviour in the runtime stop the program.
#ifdef NICKEL_FUZZ_SANITIZERS
    setEnvironment("NL_CFLAGS", "-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g");
    setEnvironment("ASAN_OPTIONS",
                   "abort_on_error=1:detect_leaks=0:detect_stack_use_after_return=0:hard_rss_limit_mb=1024");
    setEnvironment("UBSAN_OPTIONS", "abort_on_error=1");
#else
    setEnvironment("NL_CFLAGS", "-fsanitize=undefined -fsanitize-undefined-trap-on-error");
#endif

    uint64_t built = 0, timeouts = 0, failures = 0, index = start;
    // Gives up when almost nothing passes the checker.
    for (; built < count && index < start + 100 * count; ++index)
    {
        Random random{std::mt19937_64(seed * 0x9E3779B97F4A7C15ULL + index)};
        const Seed &original = seeds[random.below(seeds.size())];
        std::string text = original.text;
        for (size_t n = 1 + random.below(random.below(4) ? 2 : 5); n > 0; --n)
            if (random.below(3))
                mutate(text, seeds, random);
            else
                useBoundary(text, random);
        const char *level = random.below(2) ? "-O2" : "-O0";

        std::string path = utf8Of(original.path);
        writeFile(work / "current.nl", text);
        writeFile(work / "current.txt", "seed " + std::to_string(seed) + " start " + std::to_string(index) + " from " +
                                            path + "\n");
        LoadResult loaded = loadProject(path, text);
        if (!loaded.errors.empty() || !analyze(loaded.project).empty() || !monomorphize(loaded.project).empty() ||
            declaresExtern(loaded.project))
            continue;
        ++built;

        std::string name = std::to_string(seed) + "-" + std::to_string(index);
        auto fail = [&](const std::string &reason)
        {
            ++failures;
            writeFile(work / ("failed-" + name + ".nl"), text);
            std::string report = readFile(errors);
            if (report.size() > 2000)
                report.erase(0, report.size() - 2000);
            std::fprintf(stderr, "input %llu at %s from %s: %s\n%s", static_cast<unsigned long long>(index), level,
                         path.c_str(), reason.c_str(), report.c_str());
            std::fflush(stderr);
        };

        fs::path exe = work / ("program-" + name + ".exe");
        writeFile(errors, "");
        if (!buildExecutable(generate(loaded.project), exe, level))
        {
            fail("the checker passed it, but it does not build");
            continue;
        }
        for (const char *stress : {"0", "1"})
        {
            setEnvironment("NL_GC_STRESS", stress);
            Outcome outcome = run(exe, scratch, errors);
            if (outcome.timedOut)
            {
                ++timeouts;
                break;
            }
            if (outcome.crashed)
            {
                fail("died with status " + std::to_string(outcome.status) + " with NL_GC_STRESS=" + stress);
                break;
            }
        }
        std::error_code ignored;
        fs::remove(exe, ignored);
    }
    std::printf("%llu programs built from %llu inputs of seed %llu: %llu timed out, %llu failed\n",
                static_cast<unsigned long long>(built), static_cast<unsigned long long>(index - start),
                static_cast<unsigned long long>(seed), static_cast<unsigned long long>(timeouts),
                static_cast<unsigned long long>(failures));
    return failures || built < count ? 1 : 0;
}
