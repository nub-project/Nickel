#include "lsp.hpp"

#include "editorconfig.hpp"
#include "format.hpp"
#include "json.hpp"
#include "lexer.hpp"
#include "loader.hpp"
#include "monomorph.hpp"
#include "parser.hpp"
#include "pathutil.hpp"
#include "sema.hpp"
#include "utf8.hpp"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>

namespace
{

constexpr size_t MaxMessage = 64 * 1024 * 1024;

std::string uriToPath(const std::string &uri)
{
    if (uri.rfind("file://", 0) != 0)
        return uri.substr(uri.find(':') + 1); // an unsaved buffer such as untitled:Untitled-1
    std::string path;
    for (size_t i = 7; i < uri.size(); ++i)
    {
        int byte = 0;
        if (uri[i] == '%' && i + 2 < uri.size() &&
            std::from_chars(uri.data() + i + 1, uri.data() + i + 3, byte, 16).ptr == uri.data() + i + 3)
        {
            path += static_cast<char>(byte);
            i += 2;
        }
        else
            path += uri[i];
    }
#ifdef _WIN32
    if (path.size() > 2 && path[0] == '/' && path[2] == ':')
        path.erase(0, 1);
    else if (!path.empty() && path[0] != '/')
        path = "//" + path; // file://server/share
#endif
    return path;
}

std::string pathToUri(const std::string &path)
{
    std::error_code ignored;
    std::string full = genericUtf8Of(std::filesystem::absolute(pathFromUtf8(path), ignored).lexically_normal());
    std::string uri = full.rfind("//", 0) == 0 ? "file:" : full.rfind('/', 0) == 0 ? "file://" : "file:///";
    for (unsigned char c : full)
        if (std::isalnum(c) || std::string("/-_.~:").find(c) != std::string::npos)
            uri += static_cast<char>(c);
        else
        {
            const char *digits = "0123456789ABCDEF";
            uri += {'%', digits[c >> 4], digits[c & 15]};
        }
    return uri;
}

// The text of a line, counted from 1, without its line break.
std::string lineOf(const std::string &text, int line)
{
    size_t start = 0;
    for (int i = 1; i < line && start != std::string::npos; ++i)
    {
        start = text.find('\n', start);
        if (start != std::string::npos)
            ++start;
    }
    if (start == std::string::npos)
        return "";
    std::string found = text.substr(start, text.find('\n', start) - start);
    if (!found.empty() && found.back() == '\r')
        found.pop_back();
    return found;
}

// The protocol counts lines from 0 and characters in UTF-16 units; the compiler counts both from 1, in code points.
Json position(const std::string &text, int line, int col)
{
    std::string content = lineOf(text, line);
    int units = 0, point = 1;
    for (size_t at = 0, size = 1; at < content.size() && point < col; at += size, ++point)
        units += decodeUtf8(content, at, size) > 0xFFFF ? 2 : 1;
    return Json::object({{"line", std::max(line - 1, 0)}, {"character", units + std::max(col - point, 0)}});
}

int column(const std::string &text, int line, int units)
{
    std::string content = lineOf(text, line);
    int col = 1;
    for (size_t at = 0, size = 1; at < content.size() && units > 0; at += size, ++col)
        units -= decodeUtf8(content, at, size) > 0xFFFF ? 2 : 1;
    return col;
}

Json range(const std::string &text, int line, int col, int length)
{
    return Json::object({{"start", position(text, line, col)}, {"end", position(text, line, col + length)}});
}

struct Document
{
    std::string path;
    std::string text;
    // From the last time the program could be read, so that an unfinished line does not take everything away.
    SymbolIndex index;
    std::unordered_map<std::string, std::string> sources; // the texts `index` was made from, by Module::path
};

class Server
{
  public:
    explicit Server(std::ostream &out) : out_(out) {}

    std::optional<int> handle(const Json &message)
    {
        const std::string &method = message["method"].text;
        const Json &id = message["id"];
        const Json &params = message["params"];
        const std::string &uri = params["textDocument"]["uri"].text;

        if (method == "exit")
            return shutdown_ ? 0 : 1;
        if (method == "initialize")
            reply(id, initialize());
        else if (method == "shutdown")
        {
            shutdown_ = true;
            reply(id, {});
        }
        else if (method == "textDocument/didOpen")
            change(uri, params["textDocument"]["text"].text);
        else if (method == "textDocument/didChange")
        {
            const Json &changes = params["contentChanges"];
            if (!changes.items.empty())
                change(uri, changes.items.back()["text"].text);
        }
        else if (method == "textDocument/didClose")
        {
            documents_.erase(uri);
            publish(uri, Json::array());
            analyzeAll();
        }
        else if (method == "textDocument/hover")
            reply(id, hover(uri, params["position"]));
        else if (method == "textDocument/definition")
            reply(id, definition(uri, params["position"]));
        else if (method == "textDocument/formatting")
            reply(id, formatting(uri));
        else if (id.kind != Json::Kind::Null && !method.empty())
            send(Json::object({{"jsonrpc", "2.0"},
                               {"id", id},
                               {"error", Json::object({{"code", -32601}, {"message", "unknown method " + method}})}}));
        return std::nullopt;
    }

  private:
    std::ostream &out_;
    std::map<std::string, Document> documents_; // by URI
    bool shutdown_ = false;

    void send(const Json &message)
    {
        std::string body = message.dump();
        out_ << "Content-Length: " << body.size() << "\r\n\r\n" << body << std::flush;
    }

    void reply(const Json &id, Json result)
    {
        send(Json::object({{"jsonrpc", "2.0"}, {"id", id}, {"result", std::move(result)}}));
    }

    void publish(const std::string &uri, Json diagnostics)
    {
        send(Json::object(
            {{"jsonrpc", "2.0"},
             {"method", "textDocument/publishDiagnostics"},
             {"params", Json::object({{"uri", uri}, {"diagnostics", std::move(diagnostics)}})}}));
    }

    static Json initialize()
    {
        return Json::object(
            {{"capabilities", Json::object({{"textDocumentSync", Json::object({{"openClose", true}, {"change", 1}})},
                                            {"hoverProvider", true},
                                            {"definitionProvider", true},
                                            {"documentFormattingProvider", true}})},
             {"serverInfo", Json::object({{"name", "nickel"}, {"version", NICKEL_VERSION}})}});
    }

    void change(const std::string &uri, const std::string &text)
    {
        Document &document = documents_[uri];
        document.path = uriToPath(uri);
        document.text = text;
        analyzeAll();
    }

    // Any open file may import the one that changed.
    void analyzeAll()
    {
        Overlay overlay;
        for (const auto &[uri, document] : documents_)
            overlay[fileKey(document.path)] = document.text;
        for (auto &[uri, document] : documents_)
            publish(uri, analyzeOne(document, overlay));
    }

    static Json analyzeOne(Document &document, const Overlay &overlay)
    {
        LoadResult loaded = loadProject(document.path, document.text, overlay);
        std::vector<Diagnostic> errors = std::move(loaded.errors);
        if (errors.empty())
        {
            SymbolIndex index;
            errors = analyze(loaded.project, &index);
            if (errors.empty())
                errors = monomorphize(loaded.project);
            document.index = std::move(index);
            document.sources = loaded.sources;
        }

        const std::string key = fileKey(document.path);
        Json found = Json::array();
        const Diagnostic *elsewhere = nullptr;
        for (const Diagnostic &error : errors)
        {
            if (!error.file.empty() && fileKey(error.file) != key)
            {
                elsewhere = elsewhere ? elsewhere : &error;
                continue;
            }
            found.items.push_back(diagnostic(document.text, error.line, error.col, error.message));
        }
        // Otherwise a file whose import is broken would look fine although it was never checked.
        if (elsewhere && found.items.empty())
        {
            Pos at = importOf(loaded.project, elsewhere->file);
            found.items.push_back(diagnostic(document.text, at.line, at.col,
                                             "error in " + elsewhere->file + ":" + std::to_string(elsewhere->line) +
                                                 ": " + elsewhere->message));
        }
        return found;
    }

    // The import of the open file that brings in `file`, or its first import when another file does.
    static Pos importOf(const Project &project, const std::string &file)
    {
        Pos first{1, 1};
        bool any = false;
        for (const Module &module : project.modules)
            if (module.isMain)
                for (const StmtPtr &item : module.program.items)
                    if (auto *import = std::get_if<ImportDecl>(&item->node))
                    {
                        if (import->module >= 0 && project.modules[import->module].path == file)
                            return {item->line, item->col};
                        if (!any)
                            first = {item->line, item->col};
                        any = true;
                    }
        return first;
    }

    static Json diagnostic(const std::string &text, int line, int col, const std::string &message)
    {
        line = std::max(line, 1);
        col = std::max(col, 1);
        int length = 1;
        for (const Token &token : tokenize(text))
            if (token.line == line && token.col == col && token.kind != TokenKind::Eof && token.end > token.begin)
                length = static_cast<int>(utf8Length(text.substr(token.begin, token.end - token.begin)));
        return Json::object(
            {{"range", range(text, line, col, length)}, {"severity", 1}, {"source", "nickel"}, {"message", message}});
    }

    struct Found
    {
        const Document *document;
        const SymbolIndex::Reference *reference;
    };

    std::optional<Found> referenceAt(const std::string &uri, const Json &at) const
    {
        auto open = documents_.find(uri);
        if (open == documents_.end())
            return std::nullopt;
        const Document &document = open->second;
        int line = at["line"].integer() + 1;
        int col = column(document.text, line, at["character"].integer());
        for (const Token &token : tokenize(document.text))
        {
            if (token.kind != TokenKind::Identifier || token.line != line || col < token.col ||
                col > token.col + static_cast<int>(utf8Length(token.text)))
                continue;
            for (const SymbolIndex::Reference &reference : document.index.references)
                if (reference.at.line == token.line && reference.at.col == token.col && reference.name == token.text &&
                    reference.at.file == document.path)
                    return Found{&document, &reference};
        }
        return std::nullopt;
    }

    Json hover(const std::string &uri, const Json &at) const
    {
        auto found = referenceAt(uri, at);
        if (!found)
            return {};
        const SymbolIndex::Reference &reference = *found->reference;
        return Json::object(
            {{"contents", Json::object({{"kind", "markdown"}, {"value", "```nl\n" + reference.hover + "\n```"}})},
             {"range", range(found->document->text, reference.at.line, reference.at.col,
                             static_cast<int>(utf8Length(reference.name)))}});
    }

    Json definition(const std::string &uri, const Json &at) const
    {
        auto found = referenceAt(uri, at);
        if (!found)
            return {};
        const SymbolIndex::Location &target = found->reference->target;
        if (target.file.empty() || target.file[0] == '<')
            return {}; // the standard library is part of the compiler and has no file to open
        const std::string key = fileKey(target.file);
        std::string targetUri, text;
        for (const auto &[openUri, document] : documents_)
            if (fileKey(document.path) == key)
            {
                targetUri = openUri;
                text = document.text;
            }
        if (targetUri.empty())
        {
            targetUri = pathToUri(target.file);
            auto source = found->document->sources.find(target.file);
            if (source != found->document->sources.end())
                text = source->second;
        }
        return Json::object({{"uri", targetUri}, {"range", range(text, target.line, target.col, 0)}});
    }

    Json formatting(const std::string &uri) const
    {
        auto open = documents_.find(uri);
        if (open == documents_.end())
            return {};
        const std::string &text = open->second.text;
        std::vector<Token> tokens = tokenize(text);
        for (const Token &token : tokens)
            if (token.kind == TokenKind::Error)
                return {};
        if (!parse(tokens).errors.empty())
            return {};
        std::string result = ::format(text, editorConfigOptions(pathFromUtf8(open->second.path)));
        if (result == text)
            return Json::array();
        int lines = static_cast<int>(std::count(text.begin(), text.end(), '\n')) + 1;
        int last = static_cast<int>(utf8Length(lineOf(text, lines))) + 1;
        Json whole = Json::object({{"start", position(text, 1, 1)}, {"end", position(text, lines, last)}});
        return Json::array({Json::object({{"range", whole}, {"newText", result}})});
    }
};

// The length from the headers of the next message, or nothing when the input has ended or cannot be followed.
std::optional<size_t> readHeaders(std::istream &in)
{
    size_t length = 0;
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            return length > 0 && length <= MaxMessage ? std::optional<size_t>(length) : std::nullopt;
        const std::string name = "Content-Length: ";
        if (line.rfind(name, 0) == 0)
            std::from_chars(line.data() + name.size(), line.data() + line.size(), length);
    }
    return std::nullopt;
}

} // namespace

int serveLsp(std::istream &in, std::ostream &out)
{
    Server server(out);
    while (auto length = readHeaders(in))
    {
        std::string body(*length, '\0');
        if (!in.read(body.data(), static_cast<std::streamsize>(body.size())))
            break;
        std::optional<Json> message = Json::parse(body);
        if (!message)
            continue;
        try
        {
            if (auto code = server.handle(*message))
                return *code;
        }
        catch (const std::exception &error)
        {
            std::cerr << "nickel lsp: " << error.what() << '\n';
        }
    }
    return 1;
}
