#include "json.hpp"

#include "utf8.hpp"

#include <charconv>
#include <cstdio>
#include <cstdlib>

namespace
{

constexpr int MaxDepth = 100;

struct Reader
{
    const std::string &src;
    size_t pos = 0;
    bool failed = false;

    void skipSpace()
    {
        while (pos < src.size() && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\n' || src[pos] == '\r'))
            ++pos;
    }

    bool match(char c)
    {
        skipSpace();
        if (pos >= src.size() || src[pos] != c)
            return false;
        ++pos;
        return true;
    }

    bool word(const char *expected)
    {
        std::string text = expected;
        if (src.compare(pos, text.size(), text) != 0)
            return false;
        pos += text.size();
        return true;
    }

    int hex4()
    {
        int value = 0;
        if (pos + 4 > src.size())
            failed = true;
        else if (std::from_chars(src.data() + pos, src.data() + pos + 4, value, 16).ptr != src.data() + pos + 4)
            failed = true;
        pos += 4;
        return value;
    }

    std::string string()
    {
        std::string out;
        while (pos < src.size() && src[pos] != '"')
        {
            char c = src[pos++];
            if (c != '\\')
            {
                out += c;
                continue;
            }
            char escape = pos < src.size() ? src[pos++] : '\0';
            switch (escape)
            {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'u':
            {
                int code = hex4();
                if (code >= 0xD800 && code < 0xDC00 && word("\\u"))
                    code = 0x10000 + ((code - 0xD800) << 10) + (hex4() - 0xDC00);
                appendUtf8(out, code);
                break;
            }
            default: out += escape;
            }
        }
        if (!match('"'))
            failed = true;
        return out;
    }

    Json value(int depth)
    {
        skipSpace();
        if (depth > MaxDepth || pos >= src.size())
        {
            failed = true;
            return {};
        }
        if (match('"'))
            return Json(string());
        if (match('['))
        {
            Json out = Json::array();
            if (match(']'))
                return out;
            do
                out.items.push_back(value(depth + 1));
            while (!failed && match(','));
            failed = !match(']') || failed;
            return out;
        }
        if (match('{'))
        {
            Json out = Json::object();
            if (match('}'))
                return out;
            do
            {
                if (!match('"'))
                {
                    failed = true;
                    return out;
                }
                out.keys.push_back(string());
                failed = !match(':') || failed;
                out.items.push_back(value(depth + 1));
            } while (!failed && match(','));
            failed = !match('}') || failed;
            return out;
        }
        if (word("true"))
            return true;
        if (word("false"))
            return false;
        if (word("null"))
            return {};
        char *end = nullptr;
        Json out;
        out.kind = Json::Kind::Number;
        out.number = std::strtod(src.c_str() + pos, &end);
        failed = end == src.c_str() + pos;
        pos = end - src.c_str();
        return out;
    }
};

void quote(const std::string &text, std::string &out)
{
    out += '"';
    for (char c : text)
    {
        if (c == '"' || c == '\\')
            out += std::string("\\") + c;
        else if (c == '\n')
            out += "\\n";
        else if (static_cast<unsigned char>(c) < 0x20)
        {
            char escaped[8];
            std::snprintf(escaped, sizeof escaped, "\\u%04x", c);
            out += escaped;
        }
        else
            out += c;
    }
    out += '"';
}

void write(const Json &value, std::string &out)
{
    switch (value.kind)
    {
    case Json::Kind::Null: out += "null"; break;
    case Json::Kind::Bool: out += value.flag ? "true" : "false"; break;
    case Json::Kind::Number:
    {
        char digits[32];
        std::snprintf(digits, sizeof digits, "%.17g", value.number);
        out += digits;
        break;
    }
    case Json::Kind::String: quote(value.text, out); break;
    case Json::Kind::Array:
    case Json::Kind::Object:
    {
        bool object = value.kind == Json::Kind::Object;
        out += object ? '{' : '[';
        for (size_t i = 0; i < value.items.size(); ++i)
        {
            if (i)
                out += ',';
            if (object)
            {
                quote(value.keys[i], out);
                out += ':';
            }
            write(value.items[i], out);
        }
        out += object ? '}' : ']';
        break;
    }
    }
}

} // namespace

Json Json::array(std::vector<Json> values)
{
    Json out;
    out.kind = Kind::Array;
    out.items = std::move(values);
    return out;
}

Json Json::object(std::vector<std::pair<std::string, Json>> members)
{
    Json out;
    out.kind = Kind::Object;
    for (auto &[key, value] : members)
    {
        out.keys.push_back(std::move(key));
        out.items.push_back(std::move(value));
    }
    return out;
}

const Json &Json::operator[](const std::string &key) const
{
    static const Json missing;
    for (size_t i = 0; i < keys.size(); ++i)
        if (keys[i] == key)
            return items[i];
    return missing;
}

std::string Json::dump() const
{
    std::string out;
    write(*this, out);
    return out;
}

std::optional<Json> Json::parse(const std::string &source)
{
    Reader reader{source};
    Json value = reader.value(0);
    reader.skipSpace();
    if (reader.failed || reader.pos != source.size())
        return std::nullopt;
    return value;
}
