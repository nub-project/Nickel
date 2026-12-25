#pragma once
#include <filesystem>
#include <string>
#include <vector>

// A directory for throwaway files that only this user can reach, removed with its contents. Throws
// std::filesystem::filesystem_error when it cannot be made.
class TemporaryDirectory
{
  public:
    TemporaryDirectory();
    ~TemporaryDirectory();
    TemporaryDirectory(const TemporaryDirectory &) = delete;
    TemporaryDirectory &operator=(const TemporaryDirectory &) = delete;

    // Path for an executable named after a source file (adds .exe on Windows).
    std::filesystem::path executable(const std::string &name) const;

    const std::filesystem::path &path() const { return path_; }

  private:
    std::filesystem::path path_;
};

// Compiles LLVM IR and the built-in C runtime into an executable using clang and the system C compiler. `level` is
// the optimization flag, -O0 to -O3, given to both.
bool buildExecutable(const std::string &ir, const std::filesystem::path &exe, const std::string &level);

// Runs an executable with the UTF-8 arguments, passing stdin/stdout through, and returns its exit code.
int runExecutable(const std::filesystem::path &exe, const std::vector<std::string> &args);
