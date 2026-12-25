#pragma once
#include <string>
#include <unordered_map>
#include <vector>

#include "ast.hpp"
#include "diag.hpp"

struct LoadResult
{
    Project project;
    std::vector<Diagnostic> errors;
    std::unordered_map<std::string, std::string> sources; // by the file name used in diagnostics
};

// Reads the main file and, following every import, the files and standard library modules it needs.
LoadResult loadProject(const std::string &entryPath);
// The same, with the text of the main file already at hand.
LoadResult loadProject(const std::string &entryPath, const std::string &source);
