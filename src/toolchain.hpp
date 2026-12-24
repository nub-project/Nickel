#pragma once
#include <filesystem>
#include <string>
#include <vector>

// Path for a throwaway executable named after a source file (adds .exe on Windows).
std::filesystem::path temporaryExecutable(const std::string &name);

// Compiles LLVM IR and the built-in C runtime into an executable using clang and the system C compiler. `level` is
// the optimization flag, -O0 to -O3, given to both.
bool buildExecutable(const std::string &ir, const std::filesystem::path &exe, const std::string &level);

// Runs an executable with the UTF-8 arguments, passing stdin/stdout through, and returns its exit code.
int runExecutable(const std::filesystem::path &exe, const std::vector<std::string> &args);
