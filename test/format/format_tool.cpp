// Test driver for the formatter: format_tool <input> <output> [--tabs] [--indent=N] [--max=N] [--next-line] [--crlf]
// [--config-for=<path>] takes the options that .editorconfig files give to that path.
#include "editorconfig.hpp"
#include "format.hpp"
#include "pathutil.hpp"

#include <fstream>
#include <iterator>
#include <string>

int main(int argc, char **argv)
{
    FormatOptions options;
    for (int i = 3; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--tabs")
            options.useTabs = true;
        else if (arg == "--next-line")
            options.nextLineBraces = true;
        else if (arg == "--crlf")
            options.crlf = true;
        else if (arg.starts_with("--config-for="))
            options = editorConfigOptions(pathFromUtf8(arg.substr(13)));
        else if (arg.starts_with("--indent="))
            options.indentSize = std::stoi(arg.substr(9));
        else if (arg.starts_with("--max="))
            options.maxLineLength = std::stoi(arg.substr(6));
        else
            return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (argc < 3 || !in)
        return 2;
    std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    std::ofstream(argv[2], std::ios::binary) << format(source, options);
}
