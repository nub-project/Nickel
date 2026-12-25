#pragma once
#include <vector>

#include "ast.hpp"
#include "diag.hpp"

// Checks names and types and fills in Expr::type. Returns every error found.
// Where the program says what each name means, for editors. Filled by analyze when asked for.
struct SymbolIndex
{
    struct Location
    {
        std::string file; // the Module::path; a library in angle brackets has no file
        int line = 0;
        int col = 0;
    };
    struct Reference
    {
        Location at;
        std::string name; // as written there, which gives its length
        std::string hover;
        Location target;
    };
    std::vector<Reference> references; // declarations refer to themselves
};

std::vector<Diagnostic> analyze(Project &project, SymbolIndex *index = nullptr);
