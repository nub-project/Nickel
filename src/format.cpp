#include "format.hpp"

#include "lexer.hpp"
#include "utf8.hpp"

#include <algorithm>
#include <set>
#include <vector>

namespace
{

using K = TokenKind;

constexpr size_t None = static_cast<size_t>(-1);

// A token, a comment, or a whole template literal, which is never touched inside.
struct Atom
{
    K kind;
    std::string text;
    int newlines = 0;     // in the source, before the atom
    size_t match = None;  // the other bracket of a pair
    bool block = false;   // a brace around statements or members, not around a literal
    bool generic = false; // '<', '>' or ',' of a type argument or parameter list
    bool unary = false;
    bool switchExpr = false; // the '{' of a switch expression
    bool enumBody = false;
};

bool isOpener(K kind)
{
    return kind == K::LParen || kind == K::LBracket || kind == K::LBrace;
}
bool isCloser(K kind)
{
    return kind == K::RParen || kind == K::RBracket || kind == K::RBrace;
}
bool isTypeKeyword(K kind)
{
    return kind >= K::TypeInt && kind <= K::TypeVoid;
}
bool followsBlock(K kind)
{
    return kind == K::KwElse || kind == K::KwElif || kind == K::KwCatch || kind == K::KwFinally;
}
bool isLineComment(const Atom &atom)
{
    return atom.kind == K::Comment && atom.text.starts_with("//");
}

std::string rewriteLines(const std::string &text, const std::string &eol, bool trim)
{
    std::string out, line;
    auto flush = [&]
    {
        line.erase(line.find_last_not_of(trim ? " \t\r\f\v" : "\r") + 1);
        out += line;
        line.clear();
    };
    for (char c : text)
    {
        if (c != '\n')
        {
            line += c;
            continue;
        }
        flush();
        out += eol;
    }
    flush();
    return out;
}

std::vector<Atom> readAtoms(const std::string &source, const std::vector<Token> &tokens, const FormatOptions &options)
{
    std::vector<Atom> atoms;
    size_t previousEnd = 0;
    for (size_t i = 0; tokens[i].kind != K::Eof; ++i)
    {
        const Token &first = tokens[i];
        for (int depth = 0; tokens[i].kind == K::TemplateStart || depth > 0; ++i)
        {
            depth += tokens[i].kind == K::TemplateStart ? 1 : tokens[i].kind == K::TemplateEnd ? -1 : 0;
            if (depth == 0)
                break;
        }
        Atom atom{first.kind, source.substr(first.begin, tokens[i].end - first.begin)};
        atom.newlines = static_cast<int>(std::count(source.begin() + previousEnd, source.begin() + first.begin, '\n'));
        if (atom.kind == K::Comment)
            atom.text = rewriteLines(atom.text, options.crlf ? "\r\n" : "\n", options.trimTrailingWhitespace);
        previousEnd = tokens[i].end;
        atoms.push_back(std::move(atom));
    }
    return atoms;
}

class Formatter
{
  public:
    Formatter(std::vector<Atom> atoms, const FormatOptions &options)
        : atoms_(std::move(atoms)), options_(options), eol_(options.crlf ? "\r\n" : "\n")
    {
        matchBrackets();
        markGenerics();
        markBraces();
        markUnary();
    }

    std::string run()
    {
        std::string out;
        do
            out = layout();
        while (wrapLongLines());
        return out;
    }

  private:
    // An open bracket (or the file) and the indentation, in levels, of what belongs to it.
    struct Frame
    {
        size_t open;
        int base; // of the closing bracket
        int content;
        int item; // of the first line of the current statement or list item
    };

    struct Line
    {
        int width = 0;
        std::vector<size_t> lists; // openers of the lists that start or have a separator on this line
    };

    std::vector<Atom> atoms_;
    FormatOptions options_;
    std::string eol_;
    std::set<size_t> wrapped_; // openers of the lists that take one item per line
    std::vector<Line> lines_;
    std::vector<std::pair<int, int>> ends_; // line and column where each atom ends

    size_t next(size_t i) const
    {
        for (++i; i < atoms_.size(); ++i)
            if (atoms_[i].kind != K::Comment)
                return i;
        return None;
    }
    size_t previous(size_t i) const
    {
        while (i-- > 0)
            if (atoms_[i].kind != K::Comment)
                return i;
        return None;
    }
    K kindAt(size_t i) const { return i == None ? K::Eof : atoms_[i].kind; }

    void matchBrackets()
    {
        std::vector<size_t> open;
        for (size_t i = 0; i < atoms_.size(); ++i)
        {
            if (isOpener(atoms_[i].kind))
                open.push_back(i);
            else if (isCloser(atoms_[i].kind) && !open.empty())
            {
                atoms_[i].match = open.back();
                atoms_[open.back()].match = i;
                open.pop_back();
            }
        }
    }

    // The atom that closes the type arguments opened at `open`, or None when '<' is a comparison.
    size_t closingAngle(size_t open) const
    {
        int depth = 0, parens = 0;
        bool function = false;
        for (size_t i = open; i != None; i = next(i))
        {
            K kind = atoms_[i].kind;
            switch (kind)
            {
            case K::Lt:
                ++depth;
                break;
            case K::Gt:
                --depth;
                break;
            case K::Shr:
                depth -= 2;
                break;
            case K::KwFunc:
                function = true;
                break;
            case K::LParen:
                if (kindAt(previous(i)) != K::KwFunc && kindAt(next(i)) != K::KwFunc)
                    return None;
                ++parens;
                break;
            case K::RParen:
                if (parens-- == 0)
                    return None;
                break;
            case K::Arrow:
            case K::TypeVoid:
                if (!function)
                    return None;
                break;
            case K::Identifier:
            case K::Comma:
            case K::Question:
            case K::LBracket:
            case K::RBracket:
            case K::IntLiteral:
            case K::KwExtends:
                break;
            default:
                if (!isTypeKeyword(kind))
                    return None;
            }
            if (depth <= 0)
                return depth == 0 ? i : None;
        }
        return None;
    }

    // Whether the bracket around `inside` is a '(' that declares names, as in `func f(Box<int> b)`.
    bool inDeclarations(size_t inside) const
    {
        size_t open = previous(inside);
        for (int depth = 0; open != None; open = previous(open))
        {
            if (isCloser(atoms_[open].kind))
                ++depth;
            else if (isOpener(atoms_[open].kind) && depth-- == 0)
                break;
        }
        if (kindAt(open) != K::LParen)
            return false;
        K before = kindAt(previous(open));
        if (before == K::KwFor || before == K::KwCatch || before == K::KwConstructor ||
            (atoms_[open].match != None && kindAt(next(atoms_[open].match)) == K::FatArrow))
            return true;
        for (size_t i = previous(open); i != None; i = previous(i))
        {
            K kind = atoms_[i].kind;
            if (kind == K::KwFunc)
                return kindAt(next(i)) == K::Identifier;
            if (isOpener(kind) || isCloser(kind) || kind == K::Semicolon)
                break;
        }
        return false;
    }

    // Tells `Box<int> b` from `a < b, c > d` by what comes after the '>'.
    bool followsTypeArgs(size_t name, size_t close) const
    {
        switch (kindAt(next(close)))
        {
        case K::Identifier:
        {
            switch (kindAt(previous(name)))
            {
            case K::Eof:
            case K::Semicolon:
            case K::LBrace:
            case K::RBrace:
            case K::Colon:
            case K::Arrow:
            case K::KwPublic:
            case K::KwPrivate:
            case K::KwProtected:
            case K::KwStatic:
            case K::KwFinal:
            case K::KwConst:
            case K::KwExport:
                return true;
            case K::LParen:
            case K::Comma:
                return inDeclarations(name);
            default:
                return false;
            }
        }
        case K::IntLiteral:
        case K::FloatLiteral:
        case K::StringLiteral:
        case K::CharLiteral:
        case K::KwTrue:
        case K::KwFalse:
        case K::Minus:
        case K::Bang:
        case K::Tilde:
        case K::TemplateStart:
            return false;
        default:
            return true;
        }
    }

    void markGenerics()
    {
        for (size_t i = 0; i < atoms_.size(); ++i)
        {
            size_t name = previous(i);
            if (atoms_[i].kind != K::Lt || kindAt(name) != K::Identifier)
                continue;
            size_t close = closingAngle(i);
            if (close == None || !followsTypeArgs(name, close))
                continue;
            for (size_t j = i; j <= close; ++j)
            {
                K kind = atoms_[j].kind;
                if (kind == K::Lt || kind == K::Gt || kind == K::Shr || kind == K::Comma)
                    atoms_[j].generic = true;
            }
        }
    }

    void markBraces()
    {
        bool header = false; // between a declaration keyword and its body
        for (size_t i = 0; i < atoms_.size(); ++i)
        {
            Atom &atom = atoms_[i];
            K kind = atom.kind;
            if (kind == K::KwClass || kind == K::KwStruct || kind == K::KwInterface || kind == K::KwEnum ||
                kind == K::KwConstructor || (kind == K::KwFunc && kindAt(next(i)) == K::Identifier))
                header = true;
            else if (kind == K::Semicolon)
                header = false;
            if (kind == K::LBrace && kindAt(previous(i)) == K::Identifier)
                atom.enumBody = kindAt(previous(previous(i))) == K::KwEnum;
            if (kind != K::LBrace)
                continue;
            size_t before = previous(i);
            K prev = kindAt(before);
            if (header)
                atom.block = true;
            else if (prev == K::RParen && atoms_[before].match != None)
            {
                size_t keyword = previous(atoms_[before].match);
                K lead = keyword == None ? K::Eof : kindAt(previous(keyword));
                atom.switchExpr = kindAt(keyword) == K::KwSwitch && lead != K::Eof && lead != K::Semicolon &&
                                  lead != K::LBrace && lead != K::RBrace;
                atom.block = !atom.switchExpr;
            }
            else
                atom.block =
                    prev != K::Identifier && prev != K::KwImport && !(before != None && atoms_[before].generic);
            header = false;
            if (atom.match != None)
                atoms_[atom.match].block = atom.block;
        }
    }

    bool endsValue(size_t i) const
    {
        switch (kindAt(i))
        {
        case K::Identifier:
        case K::IntLiteral:
        case K::FloatLiteral:
        case K::StringLiteral:
        case K::CharLiteral:
        case K::TemplateStart:
        case K::KwTrue:
        case K::KwFalse:
        case K::KwNull:
        case K::RParen:
        case K::RBracket:
        case K::PlusPlus:
        case K::MinusMinus:
            return true;
        case K::RBrace:
            return !atoms_[i].block;
        default:
            return false;
        }
    }

    void markUnary()
    {
        for (size_t i = 0; i < atoms_.size(); ++i)
        {
            K kind = atoms_[i].kind;
            atoms_[i].unary = kind == K::Bang || kind == K::Tilde || (kind == K::Minus && !endsValue(previous(i)));
        }
    }

    bool space(size_t p, size_t c) const
    {
        const Atom &prev = atoms_[p], &cur = atoms_[c];
        K a = prev.kind, b = cur.kind;
        if (a == K::LParen || a == K::LBracket || a == K::Dot || a == K::QuestionDot)
            return false;
        if (b == K::RParen || b == K::RBracket || b == K::Comma || b == K::Semicolon)
            return false;
        if (a == K::Comment || b == K::Comment)
            return true;
        if (b == K::Dot || b == K::QuestionDot || b == K::Question || b == K::Colon || b == K::PlusPlus ||
            b == K::MinusMinus)
            return false;
        if (prev.unary)
            return a == K::Minus && (b == K::Minus || b == K::MinusMinus || b == K::MinusAssign);
        if (cur.generic || (prev.generic && a == K::Lt))
            return false;
        if (prev.generic && (a == K::Gt || a == K::Shr) && (b == K::LParen || b == K::LBracket))
            return false;
        if (a == K::LBrace)
            return !prev.block && b != K::RBrace;
        if (b == K::RBrace)
            return !cur.block;
        if (b == K::LParen)
            return !(a == K::Identifier || a == K::RParen || a == K::RBracket || a == K::KwConstructor ||
                     a == K::KwSuper || a == K::KwFunc);
        if (b == K::LBracket)
            return !(a == K::Identifier || a == K::RParen || a == K::RBracket || a == K::Question ||
                     a == K::StringLiteral || a == K::TemplateStart || isTypeKeyword(a) ||
                     (a == K::RBrace && !prev.block));
        return true;
    }

    // Line breaks the grammar layout asks for between the code atoms q and c.
    bool mustBreak(size_t q, size_t c, const Frame &frame) const
    {
        const Atom &prev = atoms_[q], &cur = atoms_[c];
        K a = prev.kind, b = cur.kind;
        if (b == K::LBrace && cur.block)
            return a == K::Semicolon || (prev.block && (a == K::LBrace || a == K::RBrace)) ||
                   (options_.nextLineBraces && kindAt(next(c)) != K::RBrace);
        if (a == K::LBrace && prev.block)
            return b != K::RBrace;
        if (b == K::RBrace && cur.block)
            return true;
        if (a == K::RBrace && prev.block)
        {
            if (followsBlock(b))
                return options_.nextLineBraces;
            return b != K::RParen && b != K::RBracket && b != K::Comma && b != K::Semicolon && b != K::Dot &&
                   b != K::QuestionDot && b != K::LParen;
        }
        return a == K::Semicolon && (frame.open == None || atoms_[frame.open].kind == K::LBrace);
    }

    bool mayBreak(size_t q, size_t c) const
    {
        const Atom &prev = atoms_[q], &cur = atoms_[c];
        if (cur.kind == K::Comma || cur.kind == K::Semicolon || (cur.kind == K::LBrace && cur.block))
            return false;
        return !(followsBlock(cur.kind) && prev.kind == K::RBrace && prev.block);
    }

    // Whether the list that `frame` belongs to is wrapped and puts a new item after q.
    bool separatesItems(size_t q, const Frame &frame) const
    {
        if (!wrapped_.count(frame.open))
            return false;
        return q == frame.open || (atoms_[q].kind == K::Comma && !atoms_[q].generic);
    }

    // A block comment that labels the code after it on the same source line.
    bool labelsNext(size_t i) const
    {
        if (atoms_[i].kind != K::Comment || isLineComment(atoms_[i]))
            return false;
        return i + 1 < atoms_.size() && atoms_[i + 1].newlines == 0 && !isCloser(atoms_[i + 1].kind);
    }

    bool breaksBefore(size_t c, size_t q, const Frame &frame) const
    {
        const Atom &cur = atoms_[c];
        if (isLineComment(atoms_[c - 1]))
            return true;
        if (cur.kind == K::Comment)
            return cur.newlines > 0 || (q == c - 1 && separatesItems(q, frame) && labelsNext(c));
        if (q == None)
            return cur.newlines > 0;
        if (q == c - 1 && atoms_[q].kind == K::LBrace && atoms_[q].block && cur.kind == K::RBrace)
            return false;
        if (wrapped_.count(frame.open))
        {
            const Atom &open = atoms_[frame.open];
            if (c == open.match)
                return true;
            // In a switch expression `case 2, 3:` is one item.
            if (separatesItems(q, frame) &&
                (q == frame.open || !open.switchExpr || cur.kind == K::KwCase || cur.kind == K::KwDefault))
                return cur.newlines > 0 || !labelsNext(c - 1);
        }
        if (mustBreak(q, c, frame))
            return true;
        return cur.newlines > 0 && mayBreak(q, c);
    }

    bool startsItem(size_t q) const
    {
        if (q == None)
            return true;
        const Atom &prev = atoms_[q];
        return prev.kind == K::Semicolon || prev.kind == K::Comma || isOpener(prev.kind) ||
               (prev.kind == K::RBrace && prev.block);
    }

    int lineIndent(size_t c, size_t q, const Frame &frame) const
    {
        const Atom &cur = atoms_[c];
        if (isCloser(cur.kind))
            return frame.base;
        if (cur.kind == K::LBrace && cur.block)
            return frame.item;
        if (cur.kind == K::Comment && next(c) != None && isCloser(atoms_[next(c)].kind))
            return frame.content;
        return startsItem(q) || followsBlock(cur.kind) ? frame.content : frame.content + 1;
    }

    // A '(' of a call or declaration, a '[' of an array literal or a '{' of a literal, with something inside.
    bool isList(size_t i) const
    {
        const Atom &atom = atoms_[i];
        if (atom.match == None || atom.match == i + 1)
            return false;
        size_t before = previous(i);
        bool afterValue = endsValue(before) || (before != None && atoms_[before].generic);
        if (atom.kind == K::LParen)
            return kindAt(next(atom.match)) == K::FatArrow || afterValue || kindAt(before) == K::KwConstructor ||
                   kindAt(before) == K::KwSuper || kindAt(before) == K::KwFunc;
        if (atom.kind == K::LBracket)
            return !afterValue && !isTypeKeyword(kindAt(before)) && kindAt(before) != K::Question;
        return !atom.block || atom.enumBody;
    }

    std::string layout()
    {
        std::string out;
        std::vector<Frame> frames{{None, 0, 0, 0}};
        lines_.assign(1, {});
        ends_.assign(atoms_.size(), {});
        int indent = 0;
        size_t q = None; // the last atom that is not a comment
        for (size_t c = 0; c < atoms_.size(); ++c)
        {
            const Atom &cur = atoms_[c];
            Frame frame = frames.back();
            bool newLine = c > 0 && breaksBefore(c, q, frame);
            if (newLine)
            {
                out += eol_;
                if (cur.newlines > 1)
                {
                    out += eol_;
                    lines_.push_back({});
                }
                lines_.push_back({});
            }
            if (newLine || c == 0)
            {
                indent = lineIndent(c, q, frame);
                out += options_.useTabs ? std::string(indent, '\t') : std::string(indent * options_.indentSize, ' ');
                lines_.back().width = indent * options_.indentSize;
            }
            else if (space(c - 1, c))
            {
                out += ' ';
                ++lines_.back().width;
            }
            out += cur.text;
            size_t lastBreak = cur.text.rfind('\n');
            if (lastBreak == std::string::npos)
                lines_.back().width += static_cast<int>(utf8Length(cur.text));
            else
            {
                lines_.push_back({});
                lines_.back().width = static_cast<int>(utf8Length(cur.text.substr(lastBreak + 1)));
            }
            ends_[c] = {static_cast<int>(lines_.size()) - 1, lines_.back().width};

            if (cur.kind == K::Comment)
                continue;
            if (startsItem(q) && !(cur.kind == K::LBrace && cur.block))
                frames.back().item = indent;
            if (cur.kind == K::Comma && !cur.generic && frame.open != None && isList(frame.open))
                lines_.back().lists.push_back(frame.open);
            if (isOpener(cur.kind))
            {
                // A lambda body indents from its own line, which may continue the statement.
                int base = cur.kind == K::LBrace && cur.block && kindAt(q) != K::FatArrow ? frames.back().item : indent;
                frames.push_back({c, base, base + 1, base + 1});
                if (isList(c))
                    lines_.back().lists.push_back(c);
            }
            else if (isCloser(cur.kind) && frames.size() > 1)
                frames.pop_back();
            q = c;
        }
        if (!out.empty() && options_.insertFinalNewline)
            out += eol_;
        return out;
    }

    // Picks on every long line the outermost list that reaches past the limit. False when nothing is left to wrap.
    bool wrapLongLines()
    {
        bool changed = false;
        for (size_t n = 0; n < lines_.size(); ++n)
        {
            const Line &line = lines_[n];
            if (line.width <= options_.maxLineLength)
                continue;
            size_t outer = None, last = None;
            for (size_t open : line.lists)
            {
                if (wrapped_.count(open))
                    continue;
                if (last == None || open > last)
                    last = open;
                auto [endLine, endColumn] = ends_[atoms_[open].match];
                bool reaches = endLine != static_cast<int>(n) || endColumn > options_.maxLineLength;
                if (reaches && open < outer)
                    outer = open;
            }
            size_t pick = outer != None ? outer : last;
            if (pick != None)
                changed |= wrapped_.insert(pick).second;
        }
        return changed;
    }
};

} // namespace

std::string format(const std::string &source, const FormatOptions &options)
{
    std::vector<Token> tokens = tokenize(source, true);
    for (const Token &token : tokens)
        if (token.kind == K::Error)
            return source;
    std::string bom = source.starts_with("\xEF\xBB\xBF") ? "\xEF\xBB\xBF" : "";
    std::vector<Atom> atoms = readAtoms(source, tokens, options);
    return bom + Formatter(std::move(atoms), options).run();
}
