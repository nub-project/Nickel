#include "loader.hpp"

#include "pathutil.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <unordered_map>
#include <utility>

#include "lexer.hpp"
#include "parser.hpp"

namespace fs = std::filesystem;

namespace
{

struct StdSource
{
    const char *name;
    const char *text;
};

const StdSource stdSources[] = {
#include "std_sources.inc"
};

const StdSource coreSources[] = {
#include "core_sources.inc"
};

constexpr size_t MaxImportDepth = 500;

bool isFilePath(const std::string &specifier)
{
    return specifier.rfind("./", 0) == 0 || specifier.rfind("../", 0) == 0;
}

class Loader
{
  public:
    explicit Loader(const Overlay &overlay = {}) : overlay_(overlay) {}

    LoadResult run(const std::string &entryPath)
    {
        std::string source;
        if (!readFile(pathFromUtf8(entryPath), source))
        {
            errors_.push_back({0, 0, "Cannot open " + entryPath, entryPath});
            return {std::move(project_), std::move(errors_), std::move(sources_)};
        }
        return run(entryPath, source);
    }

    LoadResult run(const std::string &entryPath, const std::string &source)
    {
        for (const StdSource &lib : coreSources)
            loadModule(std::string("core:") + lib.name, std::string("<") + lib.name + ">", {}, lib.text, false);
        fs::path entry = pathFromUtf8(entryPath);
        loadModule(utf8Of(fs::weakly_canonical(entry)), entryPath, entry.parent_path(), source, true);
        return {std::move(project_), std::move(errors_), std::move(sources_)};
    }

  private:
    const Overlay overlay_;
    Project project_;
    std::vector<Diagnostic> errors_;
    std::unordered_map<std::string, std::string> sources_;
    std::vector<std::pair<std::string, std::string>> stack_; // id and display name of the modules being loaded
    std::unordered_map<std::string, int> loaded_;

    static bool readFile(const fs::path &path, std::string &out)
    {
        std::error_code ignored;
        if (fs::is_directory(path, ignored)) // Linux opens a directory and fails only when reading it
            return false;
        std::ifstream file(path, std::ios::binary);
        if (!file)
            return false;
        out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        return true;
    }

    void fail(const std::string &file, int line, int col, std::string message)
    {
        errors_.push_back({line, col, std::move(message), file});
    }

    struct Resolved
    {
        std::string id;
        std::string display;
        fs::path dir; // where relative imports of this module start; empty for the standard library
        std::string source;
    };

    bool resolve(const std::string &specifier, const fs::path &fromDir, bool fromStd, const Stmt &at,
                 const std::string &file, Resolved &out)
    {
        if (!isFilePath(specifier))
        {
            for (const StdSource &lib : stdSources)
                if (specifier == lib.name)
                {
                    out = {"std:" + specifier, "<" + specifier + ">", {}, lib.text};
                    return true;
                }
            fail(file, at.line, at.col, "there is no library '" + specifier + "'");
            return false;
        }
        if (fromStd)
        {
            fail(file, at.line, at.col, "a library cannot import files by path");
            return false;
        }
        if (isTestFile(specifier))
        {
            fail(file, at.line, at.col, "'" + specifier + "' is a test file and cannot be imported");
            return false;
        }
        try
        {
            fs::path path = (fromDir / pathFromUtf8(specifier)).lexically_normal();
            fs::path canonical = fs::weakly_canonical(path);
            // Errors quote the source line, so an import must not show what a file that is not source holds.
            if (path.extension() != ".nl" || canonical.extension() != ".nl")
            {
                fail(file, at.line, at.col, "only .nl files can be imported, not '" + specifier + "'");
                return false;
            }
            auto buffer = overlay_.empty() ? overlay_.end() : overlay_.find(fileKey(genericUtf8Of(path)));
            if (buffer != overlay_.end())
                out.source = buffer->second;
            if (buffer != overlay_.end() || (fs::is_regular_file(path) && readFile(path, out.source)))
            {
                out.id = utf8Of(canonical);
                out.display = genericUtf8Of(path);
                out.dir = path.parent_path();
                return true;
            }
        }
        catch (const std::system_error &) // a name the file system cannot hold, such as invalid UTF-8
        {
        }
        fail(file, at.line, at.col, "cannot open '" + specifier + "'");
        return false;
    }

    void loadModule(const std::string &id, const std::string &display, const fs::path &dir, const std::string &source,
                    bool isMain)
    {
        bool isCore = id.rfind("core:", 0) == 0;
        bool fromStd = isCore || id.rfind("std:", 0) == 0;
        stack_.push_back({id, display});
        sources_[display] = source;

        std::vector<Token> tokens = tokenize(source);
        size_t before = errors_.size();
        for (const Token &token : tokens)
            if (token.kind == TokenKind::Error)
                fail(display, token.line, token.col, token.text);
        Program program;
        if (errors_.size() == before)
        {
            ParseResult parsed = parse(tokens);
            for (Diagnostic &d : parsed.errors)
            {
                d.file = display;
                errors_.push_back(std::move(d));
            }
            program = std::move(parsed.program);
        }

        for (StmtPtr &item : program.items)
        {
            if (auto *func = std::get_if<FuncDecl>(&item->node); func && func->testName && !isTestFile(display))
                fail(display, item->line, item->col, "test blocks are only allowed in files named *.test.nl");
            if (auto *import = std::get_if<ImportDecl>(&item->node))
                import->module = loadImport(*import, *item, dir, fromStd, display);
            else if (!isMain && !isDeclaration(*item))
                fail(display, item->line, item->col,
                     "statements are only allowed in the main file, move this into a function");
        }

        stack_.pop_back();
        // Starts with a digit so it can never equal a name written in source.
        std::string prefix = isMain ? "" : std::to_string(project_.modules.size()) + ".";
        loaded_[id] = static_cast<int>(project_.modules.size());
        project_.modules.push_back({display, prefix, std::move(program), isMain, isCore});
    }

    static bool isDeclaration(const Stmt &s)
    {
        return std::holds_alternative<FuncDecl>(s.node) || std::holds_alternative<ClassDecl>(s.node) ||
               std::holds_alternative<EnumDecl>(s.node) || std::holds_alternative<VarDecl>(s.node);
    }

    int loadImport(const ImportDecl &import, const Stmt &at, const fs::path &dir, bool fromStd, const std::string &file)
    {
        Resolved target;
        if (!resolve(import.from, dir, fromStd, at, file, target))
            return -1;
        for (size_t i = 0; i < stack_.size(); ++i)
            if (stack_[i].first == target.id)
            {
                std::string cycle;
                for (size_t j = i; j < stack_.size(); ++j)
                    cycle += stack_[j].second + " -> ";
                fail(file, at.line, at.col, "import cycle: " + cycle + target.display);
                return -1;
            }
        auto known = loaded_.find(target.id);
        if (known != loaded_.end())
            return known->second;
        if (stack_.size() >= MaxImportDepth)
        {
            fail(file, at.line, at.col, "imports are nested too deeply");
            return -1;
        }
        loadModule(target.id, target.display, target.dir, target.source, false);
        return loaded_.at(target.id);
    }
};

} // namespace

std::string fileKey(const std::string &path)
{
    std::string key = path;
    try
    {
        key = genericUtf8Of(fs::weakly_canonical(pathFromUtf8(path)));
    }
    catch (const std::system_error &)
    {
    }
#ifdef _WIN32
    for (char &c : key)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
#endif
    return key;
}

LoadResult loadProject(const std::string &entryPath)
{
    return Loader().run(entryPath);
}

LoadResult loadProject(const std::string &entryPath, const std::string &source, const Overlay &overlay)
{
    return Loader(overlay).run(entryPath, source);
}
