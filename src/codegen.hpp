#pragma once
#include <string>
#include <vector>

#include "ast.hpp"

// Turns a program that passed sema into the text of an LLVM IR module.
// The test blocks that the program runs after its top-level statements.
struct TestRun
{
    std::vector<const FuncDecl *> blocks;
    std::string resultsPath; // one byte is appended for every finished test: P passed, F failed
};

std::string generate(const Project &project, const TestRun *tests = nullptr);
