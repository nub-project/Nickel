#include "editorconfig.hpp"

#include "pathutil.hpp"

#include <algorithm>
#include <charconv>
#include <climits>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace
{

using Properties = std::map<std::string, std::string>;

std::string trim(const std::string &text)
{
    size_t begin = text.find_first_not_of(" \t\r");
    return begin == std::string::npos ? "" : text.substr(begin, text.find_last_not_of(" \t\r") + 1 - begin);
}

std::string lower(std::string text)
{
    for (char &c : text)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    return text;
}

// `*`, `**`, `*.ext` and `*.{a,b}`; a section of any other form matches nothing.
bool matches(const std::string &glob, const std::string &name)
{
    if (glob == "*" || glob == "**")
        return true;
    if (!glob.starts_with("*."))
        return false;
    std::string list = glob.substr(2);
    if (list.starts_with('{') && list.ends_with('}'))
        list = list.substr(1, list.size() - 2);
    std::istringstream extensions(list);
    for (std::string extension; std::getline(extensions, extension, ',');)
        if (name.ends_with("." + trim(extension)))
            return true;
    return false;
}

int number(const std::string &text)
{
    int value = 0;
    const char *end = text.data() + text.size();
    auto [stop, error] = std::from_chars(text.data(), end, value);
    return error == std::errc() && stop == end && value > 0 ? value : 0;
}

// An invalid value is dropped here, so that it does not hide a valid one from a farther file.
bool isValid(const std::string &key, const std::string &value)
{
    if (key == "indent_style")
        return value == "space" || value == "tab";
    if (key == "indent_size")
        return value == "tab" || number(value) > 0;
    if (key == "tab_width")
        return number(value) > 0;
    if (key == "max_line_length")
        return value == "off" || number(value) > 0;
    if (key == "end_of_line")
        return value == "lf" || value == "crlf";
    if (key == "insert_final_newline" || key == "trim_trailing_whitespace")
        return value == "true" || value == "false";
    return key == "nickel_brace_style" && (value == "same_line" || value == "next_line");
}

struct Config
{
    bool root = false;
    Properties properties; // of the sections that match
};

Config readConfig(const std::filesystem::path &path, const std::string &name)
{
    Config config;
    std::ifstream in(path);
    bool preamble = true, applies = false;
    for (std::string line; std::getline(in, line);)
    {
        if (preamble && line.starts_with("\xEF\xBB\xBF"))
            line.erase(0, 3);
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';')
            continue;
        if (line.front() == '[' && line.back() == ']')
        {
            preamble = false;
            applies = matches(line.substr(1, line.size() - 2), name);
            continue;
        }
        size_t equals = line.find('=');
        if (equals == std::string::npos)
            continue;
        std::string key = lower(trim(line.substr(0, equals))), value = lower(trim(line.substr(equals + 1)));
        if (preamble)
            config.root |= key == "root" && value == "true";
        else if (applies && isValid(key, value))
            config.properties[key] = value;
    }
    return config;
}

} // namespace

FormatOptions editorConfigOptions(const std::filesystem::path &file)
{
    std::filesystem::path absolute = std::filesystem::absolute(file).lexically_normal();
    std::string name = utf8Of(absolute.filename());
    std::vector<Config> configs; // nearest first
    for (std::filesystem::path folder = absolute.parent_path();; folder = folder.parent_path())
    {
        configs.push_back(readConfig(folder / ".editorconfig", name));
        if (configs.back().root || folder == folder.parent_path())
            break;
    }
    Properties properties;
    std::for_each(configs.rbegin(), configs.rend(),
                  [&](const Config &config)
                  {
                      for (const auto &[key, value] : config.properties)
                          properties[key] = value;
                  });

    FormatOptions options;
    options.useTabs = properties["indent_style"] == "tab";
    int size = number(properties["indent_size"]), tabWidth = number(properties["tab_width"]);
    if (options.useTabs ? tabWidth > 0 : properties["indent_size"] == "tab")
        size = tabWidth;
    if (size > 0)
        options.indentSize = size;
    const std::string &length = properties["max_line_length"];
    if (!length.empty())
        options.maxLineLength = length == "off" ? INT_MAX : number(length);
    options.crlf = properties["end_of_line"] == "crlf";
    options.insertFinalNewline = properties["insert_final_newline"] != "false";
    options.trimTrailingWhitespace = properties["trim_trailing_whitespace"] != "false";
    options.nextLineBraces = properties["nickel_brace_style"] == "next_line";
    return options;
}
