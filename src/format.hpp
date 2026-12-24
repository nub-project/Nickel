#pragma once
#include <string>

struct FormatOptions
{
    bool useTabs = false;
    int indentSize = 4; // with tabs, the width one tab counts for
    int maxLineLength = 120;
    bool nextLineBraces = false;
    bool crlf = false;
    bool insertFinalNewline = true;
    bool trimTrailingWhitespace = true; // only comments can keep any, the rest is regenerated
};

// Changes only whitespace between tokens. A source with lexical errors is returned as it is.
std::string format(const std::string &source, const FormatOptions &options = {});
