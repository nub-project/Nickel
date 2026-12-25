#include "parser.hpp"

#include "utf8.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <stdexcept>

namespace
{

struct Abort
{
};

// Not an Abort: neither recovery nor a failed guess may continue from it.
struct TooDeep
{
};

// The tree is walked recursively by every later pass, so its height is bounded here.
constexpr int MaxDepth = 500;

struct InfixInfo
{
    int lbp; // left binding power: how strongly the operator pulls the left operand
    bool rightAssoc;
};

constexpr int UnaryBp = 13;

std::optional<InfixInfo> infixInfo(TokenKind kind)
{
    switch (kind)
    {
    case TokenKind::Assign:
    case TokenKind::PlusAssign:
    case TokenKind::MinusAssign:
    case TokenKind::StarAssign:
    case TokenKind::SlashAssign:
    case TokenKind::AmpAssign:
    case TokenKind::PipeAssign:
    case TokenKind::CaretAssign:
    case TokenKind::ShlAssign:
    case TokenKind::ShrAssign:
        return InfixInfo{1, true};
    case TokenKind::QuestionQuestion:
        return InfixInfo{2, true};
    case TokenKind::OrOr:
        return InfixInfo{3, false};
    case TokenKind::AndAnd:
        return InfixInfo{4, false};
    case TokenKind::Eq:
    case TokenKind::NotEq:
        return InfixInfo{5, false};
    case TokenKind::Lt:
    case TokenKind::Gt:
    case TokenKind::Le:
    case TokenKind::Ge:
        return InfixInfo{6, false};
    case TokenKind::Pipe:
        return InfixInfo{7, false};
    case TokenKind::Caret:
        return InfixInfo{8, false};
    case TokenKind::Amp:
        return InfixInfo{9, false};
    case TokenKind::Shl:
    case TokenKind::Shr:
        return InfixInfo{10, false};
    case TokenKind::Plus:
    case TokenKind::Minus:
        return InfixInfo{11, false};
    case TokenKind::Star:
    case TokenKind::Slash:
    case TokenKind::Percent:
        return InfixInfo{12, false};
    default:
        return std::nullopt;
    }
}

bool isAssignOp(TokenKind kind)
{
    return infixInfo(kind) && infixInfo(kind)->lbp == 1;
}

bool isAssignable(const Expr &expr)
{
    if (auto *member = std::get_if<Member>(&expr.node))
        return !member->optional;
    return std::holds_alternative<Ident>(expr.node) || std::holds_alternative<Index>(expr.node);
}

bool isTypeToken(TokenKind kind)
{
    return kind == TokenKind::TypeInt || kind == TokenKind::TypeFloat || kind == TokenKind::TypeBool ||
           kind == TokenKind::TypeString || kind == TokenKind::TypeChar;
}

std::string describe(const Token &token)
{
    if (token.kind == TokenKind::Eof)
        return "end of file";
    return "'" + token.text + "'";
}

template <class T> ExprPtr makeExpr(int line, int col, T node)
{
    return std::make_unique<Expr>(Expr{std::move(node), line, col});
}
template <class T> ExprPtr makeExpr(const Token &at, T node)
{
    return makeExpr(at.line, at.col, std::move(node));
}
template <class T> StmtPtr makeStmt(const Token &at, T node)
{
    return std::make_unique<Stmt>(Stmt{std::move(node), at.line, at.col});
}

// Hexadecimal and binary literals are bit patterns of up to 64 bits; decimal ones must fit in int (throws out_of_range).
long long intLiteralValue(const std::string &text)
{
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'b'))
        return static_cast<long long>(std::stoull(text.substr(2), nullptr, text[1] == 'x' ? 16 : 2));
    return std::stoll(text);
}

class Parser
{
  public:
    explicit Parser(const std::vector<Token> &tokens) : toks_(tokens) {}

    ParseResult run()
    {
        Program program;
        try
        {
            while (!check(TokenKind::Eof))
            {
                size_t start = pos_;
                try
                {
                    program.items.push_back(parseItem());
                }
                catch (Abort &)
                {
                    synchronize();
                    if (pos_ == start)
                        advance();
                }
            }
        }
        catch (TooDeep &)
        {
        }
        checkTypeParamNames(program);
        std::stable_sort(errors_.begin(), errors_.end(), [](const Diagnostic &a, const Diagnostic &b)
                         { return a.line != b.line ? a.line < b.line : a.col < b.col; });
        return {std::move(program), std::move(errors_)};
    }

  private:
    std::vector<Token> toks_; // a copy: a closing '>>' is split in place when it ends two type argument lists
    std::vector<std::pair<size_t, Token>> splits_; // the tokens before each split, to undo them when a guess fails
    size_t pos_ = 0;
    int forEachCount_ = 0;
    int testCount_ = 0;
    std::vector<Diagnostic> errors_;
    int depth_ = 0; // how deep in the tree the node being parsed is
    int peak_ = 0;  // the deepest node of the innermost subtree being measured

    // One level down for as long as it lives, measuring the subtree parsed under it.
    struct Level
    {
        Parser &parser;
        int outerPeak;
        explicit Level(Parser &p) : parser(p), outerPeak(p.peak_)
        {
            p.peak_ = ++p.depth_;
            p.checkDepth();
        }
        ~Level()
        {
            --parser.depth_;
            parser.peak_ = std::max(parser.peak_, outerPeak);
        }
    };

    void checkDepth()
    {
        if (peak_ <= MaxDepth)
            return;
        errors_.push_back({peek().line, peek().col, "the code is nested too deeply", ""});
        throw TooDeep{};
    }

    // A loop made the subtree parsed so far a child of a new node.
    void wrap()
    {
        ++peak_;
        checkDepth();
    }

    struct Mark
    {
        size_t pos, splits, errors;
    };
    Mark mark() const { return {pos_, splits_.size(), errors_.size()}; }
    void reset(const Mark &m)
    {
        pos_ = m.pos;
        errors_.resize(m.errors);
        while (splits_.size() > m.splits)
        {
            toks_[splits_.back().first] = splits_.back().second;
            splits_.pop_back();
        }
    }

    // Closes a type argument list. '>>', '>=' and '>>=' end it too: the rest stays as the next token.
    void expectCloseAngle(const std::string &what)
    {
        Token &token = toks_[pos_];
        if (token.kind == TokenKind::Gt)
        {
            advance();
            return;
        }
        TokenKind rest;
        switch (token.kind)
        {
        case TokenKind::Shr:
            rest = TokenKind::Gt;
            break;
        case TokenKind::Ge:
            rest = TokenKind::Assign;
            break;
        case TokenKind::ShrAssign:
            rest = TokenKind::Ge;
            break;
        default:
            fail(token, "expected " + what + " but found " + describe(token));
        }
        splits_.push_back({pos_, token});
        token.kind = rest;
        token.text.erase(0, 1);
        ++token.col;
    }

    // At '<': `<int, Box<string>>`.
    std::vector<Type> parseTypeArgs()
    {
        advance();
        std::vector<Type> args;
        do
            args.push_back(parseType());
        while (match(TokenKind::Comma));
        expectCloseAngle("'>' to close the type arguments");
        return args;
    }

    std::string parseTypeName(const std::string &what, std::vector<Type> &args)
    {
        std::string name = expect(TokenKind::Identifier, what).text;
        if (check(TokenKind::Lt))
            args = parseTypeArgs();
        return name;
    }

    // At '<' in `Name<...>`: true when the tokens up to the matching '>' read as types.
    bool skipTypeArgs(size_t &i) const
    {
        int depth = 0, parens = 0;
        bool function = false;
        for (;; ++i)
        {
            switch (toks_[i].kind)
            {
            case TokenKind::KwFunc:
                function = true;
                break;
            case TokenKind::LParen:
                if (toks_[i - 1].kind != TokenKind::KwFunc && toks_[i + 1].kind != TokenKind::KwFunc)
                    return false;
                ++parens;
                break;
            case TokenKind::RParen:
                if (parens-- == 0)
                    return false;
                break;
            case TokenKind::Arrow:
            case TokenKind::TypeVoid:
                if (!function)
                    return false;
                break;
            case TokenKind::Lt:
                ++depth;
                break;
            case TokenKind::Gt:
                --depth;
                break;
            case TokenKind::Shr:
                depth -= 2;
                break;
            case TokenKind::Identifier:
            case TokenKind::Comma:
            case TokenKind::Question:
            case TokenKind::LBracket:
            case TokenKind::RBracket:
            case TokenKind::IntLiteral:
                break;
            default:
                if (!isTypeToken(toks_[i].kind))
                    return false;
            }
            if (depth <= 0)
            {
                ++i;
                return depth == 0;
            }
        }
    }

    const Token &peek() const { return toks_[pos_]; }
    bool check(TokenKind kind) const { return peek().kind == kind; }

    const Token &advance()
    {
        const Token &token = toks_[pos_];
        if (token.kind != TokenKind::Eof)
            ++pos_;
        return token;
    }

    bool match(TokenKind kind)
    {
        if (!check(kind))
            return false;
        advance();
        return true;
    }

    [[noreturn]] void fail(const Token &at, std::string message)
    {
        errors_.push_back({at.line, at.col, std::move(message), ""});
        throw Abort{};
    }

    const Token &expect(TokenKind kind, const std::string &what)
    {
        if (!check(kind))
            fail(peek(), "expected " + what + " but found " + describe(peek()));
        return advance();
    }

    // At a modifier keyword.
    void setModifier(bool &flag)
    {
        const Token &token = advance();
        if (flag)
            errors_.push_back({token.line, token.col, "'" + token.text + "' is written twice", ""});
        flag = true;
    }

    Pos here() const { return {peek().line, peek().col}; }

    // A name being declared. Sema rejects 'this' for variables itself; every other declaration is checked here.
    std::string declaredName(const std::string &what)
    {
        const Token &name = expect(TokenKind::Identifier, what);
        if (name.text == "this")
            errors_.push_back({name.line, name.col, "'this' is reserved", ""});
        return name.text;
    }

    // After an error, skip to a place where a new statement plausibly starts.
    void synchronize()
    {
        while (!check(TokenKind::Eof))
        {
            if (pos_ > 0 && toks_[pos_ - 1].kind == TokenKind::Semicolon)
                return;
            switch (peek().kind)
            {
            case TokenKind::KwFunc:
            case TokenKind::KwIf:
            case TokenKind::KwWhile:
            case TokenKind::KwSwitch:
            case TokenKind::KwFor:
            case TokenKind::KwReturn:
            case TokenKind::KwBreak:
            case TokenKind::KwContinue:
            case TokenKind::KwTry:
            case TokenKind::KwThrow:
            case TokenKind::KwConst:
            case TokenKind::KwClass:
            case TokenKind::KwInterface:
            case TokenKind::KwStruct:
            case TokenKind::KwAbstract:
            case TokenKind::KwFinal:
            case TokenKind::KwEnum:
            case TokenKind::KwImport:
            case TokenKind::KwExport:
            case TokenKind::KwExtern:
            case TokenKind::RBrace:
                return;
            default:
                if (isTypeToken(peek().kind))
                    return;
                advance();
            }
        }
    }

    // At 'func'. The result takes every suffix that follows, so `func() -> int?` returns int?.
    Type parseFunctionType()
    {
        expect(TokenKind::KwFunc, "'func'");
        expect(TokenKind::LParen, "'('");
        std::vector<Type> params;
        if (!check(TokenKind::RParen))
        {
            do
                params.push_back(parseType());
            while (match(TokenKind::Comma));
        }
        expect(TokenKind::RParen, "')'");
        Type result = Type::Void;
        if (match(TokenKind::Arrow) && !match(TokenKind::TypeVoid))
            result = parseType();
        return Type::function(std::move(params), std::move(result));
    }

    bool startsFunctionType() const
    {
        return check(TokenKind::KwFunc) && toks_[pos_ + 1].kind == TokenKind::LParen;
    }

    bool startsParenthesizedType() const
    {
        return check(TokenKind::LParen) && toks_[pos_ + 1].kind == TokenKind::KwFunc;
    }

    // int, int[3] (fixed array), int[] (list). In int[2][] the leftmost bracket is the outermost:
    // an array of two lists of int.
    Type parseType()
    {
        Level level(*this);
        if (check(TokenKind::KwFunc))
        {
            Type type = parseFunctionType();
            if (check(TokenKind::Question) || check(TokenKind::LBracket))
                fail(peek(), "put the function type in parentheses to make it nullable or an array");
            return type;
        }
        Type type;
        if (startsParenthesizedType())
        {
            advance();
            type = parseFunctionType();
            expect(TokenKind::RParen, "')'");
        }
        else
            type = parseBaseType();
        type.nullable = match(TokenKind::Question);
        std::vector<std::pair<long long, bool>> dimensions; // length (0 means a list) and whether it is followed by ?
        while (match(TokenKind::LBracket))
        {
            wrap();
            if (match(TokenKind::RBracket))
            {
                dimensions.push_back({0, match(TokenKind::Question)});
                continue;
            }
            const Token &length = expect(TokenKind::IntLiteral, "an array length or ']'");
            long long value = 0;
            try
            {
                value = intLiteralValue(length.text);
            }
            catch (const std::out_of_range &)
            {
            }
            if (value <= 0)
                fail(length, "array length must be a positive number");
            expect(TokenKind::RBracket, "']'");
            dimensions.push_back({value, match(TokenKind::Question)});
        }
        for (size_t i = dimensions.size(); i-- > 0;)
        {
            type =
                dimensions[i].first ? Type::array(std::move(type), dimensions[i].first) : Type::list(std::move(type));
            type.nullable = dimensions[i].second;
        }
        return type;
    }

    Type parseBaseType()
    {
        const Token &token = peek();
        switch (token.kind)
        {
        case TokenKind::TypeInt:
            advance();
            return Type::Int;
        case TokenKind::TypeFloat:
            advance();
            return Type::Float;
        case TokenKind::TypeBool:
            advance();
            return Type::Bool;
        case TokenKind::TypeString:
            advance();
            return Type::String;
        case TokenKind::TypeChar:
            advance();
            return Type::Char;
        case TokenKind::Identifier:
        {
            advance();
            Type type = Type::classType(token.text);
            type.at = {token.line, token.col};
            if (check(TokenKind::Lt))
                type.args = parseTypeArgs();
            return type;
        }
        default:
            fail(token, "expected a type but found " + describe(token));
        }
    }

    // A statement starting with a type: `int x`, `Point p`, `Point[] ps`, `Point[3] ps`. A bare identifier
    // starts an expression unless another identifier follows its brackets.
    bool startsDeclaration() const
    {
        if (isTypeToken(peek().kind) || check(TokenKind::KwVar) || startsFunctionType() || startsParenthesizedType())
            return true;
        if (!check(TokenKind::Identifier))
            return false;
        size_t i = pos_ + 1;
        if (toks_[i].kind == TokenKind::Lt && !skipTypeArgs(i))
            return false;
        if (toks_[i].kind == TokenKind::Question)
            ++i;
        while (toks_[i].kind == TokenKind::LBracket)
        {
            ++i;
            if (toks_[i].kind == TokenKind::IntLiteral)
                ++i;
            if (toks_[i].kind != TokenKind::RBracket)
                return false;
            ++i;
            if (toks_[i].kind == TokenKind::Question)
                ++i;
        }
        return toks_[i].kind == TokenKind::Identifier;
    }

    StmtPtr parseFunc()
    {
        const Token &keyword = advance();
        return makeStmt(keyword, parseFuncRest(false, false, true));
    }

    // `<T, U extends Shape>` after a function or class name.
    std::vector<TypeParam> parseTypeParams()
    {
        std::vector<TypeParam> params;
        const Token &open = advance();
        if (check(TokenKind::Gt))
            errors_.push_back({open.line, open.col, "a type parameter list cannot be empty", ""});
        else
            do
            {
                const Token &name = expect(TokenKind::Identifier, "a type parameter name");
                bool repeated = false;
                for (const TypeParam &seen : params)
                    repeated = repeated || seen.name == name.text;
                if (repeated)
                    errors_.push_back({name.line, name.col, "type parameter '" + name.text + "' is declared twice", ""});
                if (name.text == "this")
                    errors_.push_back({name.line, name.col, "'this' is reserved", ""});
                params.push_back({name.text, name.line, name.col, std::nullopt});
                if (match(TokenKind::KwExtends))
                    params.back().bound = parseType();
            } while (match(TokenKind::Comma));
        expect(TokenKind::Gt, "'>' to close the type parameters");
        return params;
    }

    // A type parameter may not be named like a class, struct, enum or interface of the same file.
    void checkTypeParamNames(const Program &program)
    {
        std::set<std::string> types;
        for (const StmtPtr &item : program.items)
        {
            if (auto *c = std::get_if<ClassDecl>(&item->node))
                types.insert(c->name);
            else if (auto *e = std::get_if<EnumDecl>(&item->node))
                types.insert(e->name);
        }
        for (const StmtPtr &item : program.items)
        {
            const std::vector<TypeParam> *params = nullptr;
            if (auto *f = std::get_if<FuncDecl>(&item->node))
                params = &f->typeParams;
            else if (auto *c = std::get_if<ClassDecl>(&item->node))
                params = &c->typeParams;
            if (params)
                for (const TypeParam &param : *params)
                    if (types.count(param.name))
                        errors_.push_back(
                            {param.line, param.col, "type parameter '" + param.name + "' has the name of an existing type", ""});
        }
    }

    // After `name`, at '<': the type arguments when a matching '>' is followed by `follow`.
    bool tryTypeArgs(std::vector<Type> &out, TokenKind follow)
    {
        Mark start = mark();
        try
        {
            out = parseTypeArgs();
            if (check(follow))
            {
                errors_.resize(start.errors);
                return true;
            }
        }
        catch (Abort &)
        {
        }
        reset(start);
        out.clear();
        return false;
    }

    StmtPtr parseImport()
    {
        const Token &keyword = advance();
        ImportDecl node;
        expect(TokenKind::LBrace, "'{'");
        do
        {
            node.namesAt.push_back(here());
            node.names.push_back(expect(TokenKind::Identifier, "a name to import").text);
            if (check(TokenKind::Identifier) && peek().text == "as")
            {
                advance();
                node.localsAt.push_back(here());
                node.locals.push_back(declaredName("a name after 'as'"));
            }
            else
            {
                node.localsAt.push_back(node.namesAt.back());
                node.locals.push_back(node.names.back());
            }
        } while (match(TokenKind::Comma));
        expect(TokenKind::RBrace, "'}'");
        if (!check(TokenKind::Identifier) || peek().text != "from")
            fail(peek(), "expected 'from' but found " + describe(peek()));
        advance();
        node.from = expect(TokenKind::StringLiteral, "a file or library path").text;
        expect(TokenKind::Semicolon, "';'");
        return makeStmt(keyword, std::move(node));
    }

    StmtPtr parseExtern()
    {
        const Token &keyword = advance();
        expect(TokenKind::KwFunc, "'func'");
        return makeStmt(keyword, parseFuncRest(true));
    }

    StmtPtr parseExport()
    {
        advance();
        StmtPtr item;
        if (check(TokenKind::KwFunc))
            item = parseFunc();
        else if (check(TokenKind::KwClass) || check(TokenKind::KwInterface) || check(TokenKind::KwStruct) ||
                 check(TokenKind::KwAbstract) || check(TokenKind::KwFinal))
            item = parseClass();
        else if (check(TokenKind::KwEnum))
            item = parseEnum();
        else if (check(TokenKind::KwExtern))
            item = parseExtern();
        else if (check(TokenKind::KwConst))
            item = parseStatement();
        else
            fail(peek(),
                 "expected 'func', 'class', 'interface', 'enum', 'const' or 'extern' after 'export' but found " +
                     describe(peek()));
        std::visit(
            [](auto &node)
            {
                if constexpr (requires { node.exported; })
                    node.exported = true;
            },
            item->node);
        return item;
    }

    StmtPtr parseItem()
    {
        switch (peek().kind)
        {
        case TokenKind::KwFunc:
            return startsFunctionType() ? parseStatement() : parseFunc();
        case TokenKind::KwClass:
        case TokenKind::KwInterface:
        case TokenKind::KwStruct:
        case TokenKind::KwAbstract:
        case TokenKind::KwFinal:
            return parseClass();
        case TokenKind::KwEnum:
            return parseEnum();
        case TokenKind::KwImport:
            return parseImport();
        case TokenKind::KwExtern:
            return parseExtern();
        case TokenKind::KwExport:
            return parseExport();
        default:
            return startsTest() ? parseTest() : parseStatement();
        }
    }

    // `test` is an ordinary name everywhere else. The shapes without a string literal are valid nowhere, so they
    // are read as a test with a wrong name.
    bool startsTest() const
    {
        if (!check(TokenKind::Identifier) || peek().text != "test")
            return false;
        TokenKind next = toks_[pos_ + 1].kind;
        return next == TokenKind::StringLiteral || next == TokenKind::TemplateStart ||
               (next == TokenKind::Identifier && toks_[pos_ + 2].kind == TokenKind::LBrace);
    }

    StmtPtr parseTest()
    {
        const Token &keyword = advance();
        FuncDecl func;
        func.name = "test$" + std::to_string(testCount_++);
        func.ret = Type::Void;
        const Token &name = peek();
        if (name.kind == TokenKind::StringLiteral)
        {
            func.testName = advance().text;
        }
        else
        {
            errors_.push_back({name.line, name.col, "the name of a test must be a string literal", ""});
            if (name.kind == TokenKind::TemplateStart)
                parseTemplate();
            else
                advance();
            func.testName = "";
        }
        func.body = parseBlock();
        return makeStmt(keyword, std::move(func));
    }

    StmtPtr parseSwitch()
    {
        const Token &keyword = advance();
        expect(TokenKind::LParen, "'('");
        Switch node;
        node.subject = parseExpression();
        expect(TokenKind::RParen, "')'");
        expect(TokenKind::LBrace, "'{'");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof))
        {
            SwitchArm arm;
            if (match(TokenKind::KwDefault))
                arm.isElse = true;
            else
            {
                expect(TokenKind::KwCase, "'case' or 'default'");
                do
                {
                    arm.patterns.push_back(parseExpression());
                } while (match(TokenKind::Comma));
            }
            expect(TokenKind::Colon, "':'");
            arm.body = parseBlock();
            bool afterElse = !node.arms.empty() && node.arms.back().isElse;
            node.arms.push_back(std::move(arm));
            if (afterElse)
                fail(peek(), "'default' must be the last case of a switch");
        }
        expect(TokenKind::RBrace, "'}'");
        return makeStmt(keyword, std::move(node));
    }

    StmtPtr parseEnum()
    {
        const Token &keyword = advance();
        EnumDecl node;
        node.nameAt = here();
        node.name = declaredName("an enum name");
        expect(TokenKind::LBrace, "'{'");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof))
        {
            node.membersAt.push_back(here());
            node.members.push_back(declaredName("a name"));
            if (!match(TokenKind::Comma))
                break;
        }
        expect(TokenKind::RBrace, "'}'");
        return makeStmt(keyword, std::move(node));
    }

    StmtPtr parseClass()
    {
        ClassDecl node;
        while (check(TokenKind::KwAbstract) || check(TokenKind::KwFinal))
            setModifier(check(TokenKind::KwAbstract) ? node.isAbstract : node.isFinal);
        if (!check(TokenKind::KwClass) && !check(TokenKind::KwInterface) && !check(TokenKind::KwStruct))
            fail(peek(), "expected 'class' but found " + describe(peek()));
        const Token &keyword = advance();
        node.isInterface = keyword.kind == TokenKind::KwInterface;
        node.isStruct = keyword.kind == TokenKind::KwStruct;
        if (node.isStruct && (node.isAbstract || node.isFinal))
            fail(keyword, "a struct cannot be abstract or final");
        if (node.isInterface && (node.isAbstract || node.isFinal))
            fail(keyword, "an interface cannot be abstract or final");
        if (node.isAbstract && node.isFinal)
            fail(keyword, "a class cannot be both abstract and final");
        node.nameAt = here();
        node.name = declaredName(node.isInterface ? "an interface name"
                                 : node.isStruct  ? "a struct name"
                                                  : "a class name");
        if (check(TokenKind::Lt))
            node.typeParams = parseTypeParams();
        auto parseInterfaces = [&]
        {
            do
            {
                std::vector<Type> args;
                node.interfacesAt.push_back(here());
                node.interfaces.push_back(parseTypeName("an interface name", args));
                node.interfaceArgs.push_back(std::move(args));
            } while (match(TokenKind::Comma));
        };
        if (node.isStruct && check(TokenKind::KwExtends))
            fail(peek(), "a struct cannot extend another type");
        if (node.isInterface && match(TokenKind::KwExtends))
            parseInterfaces();
        if (!node.isInterface && match(TokenKind::KwExtends))
        {
            node.baseAt = here();
            node.base = parseTypeName("a base class name", node.baseArgs);
        }
        if (!node.isInterface && match(TokenKind::KwImplements))
            parseInterfaces();
        expect(TokenKind::LBrace, "'{'");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof))
        {
            if (node.isInterface)
            {
                expect(TokenKind::KwFunc, "'func'");
                FuncDecl method;
                method.nameAt = here();
                method.name = declaredName("a method name");
                method.access = Access::Public;
                method.isAbstract = true;
                parseSignatureAndBody(method);
                node.methods.push_back(std::move(method));
                continue;
            }
            Access access = Access::Private;
            if (match(TokenKind::KwPublic))
                access = Access::Public;
            else if (match(TokenKind::KwProtected))
                access = Access::Protected;
            else
                match(TokenKind::KwPrivate);
            bool isOverride = false, isFinal = false, isAbstract = false, isStatic = false;
            for (;;)
            {
                if (check(TokenKind::KwStatic))
                    setModifier(isStatic);
                else if (check(TokenKind::KwOverride))
                    setModifier(isOverride);
                else if (check(TokenKind::KwFinal))
                    setModifier(isFinal);
                else if (check(TokenKind::KwAbstract))
                    setModifier(isAbstract);
                else
                    break;
            }
            if (!startsFunctionType() && match(TokenKind::KwFunc))
            {
                if (isFinal && isAbstract)
                    fail(peek(), "a method cannot be both abstract and final");
                if (isStatic && (isOverride || isFinal || isAbstract))
                    fail(peek(), "a static method cannot be override, final or abstract");
                node.methods.push_back(parseFuncRest(false, isAbstract));
                node.methods.back().isStatic = isStatic;
                node.methods.back().access = access;
                node.methods.back().isOverride = isOverride;
                node.methods.back().isFinal = isFinal;
                continue;
            }
            if (isOverride || isAbstract)
                fail(peek(), "'override' and 'abstract' must be followed by 'func'");
            if (match(TokenKind::KwConstructor))
            {
                if (isFinal || isStatic)
                    fail(peek(), "a constructor cannot be final or static");
                FuncDecl ctor;
                ctor.name = "constructor";
                ctor.access = access;
                parseSignatureAndBody(ctor, true);
                node.constructors.push_back(std::move(ctor));
                continue;
            }
            Type type = parseType();
            Pos fieldAt = here();
            Param field{type, declaredName("a field name"), access, isFinal};
            field.at = fieldAt;
            if (isStatic)
            {
                ExprPtr init = match(TokenKind::Assign) ? parseExpression() : nullptr;
                node.staticFields.push_back({std::move(field), std::move(init)});
            }
            else
                node.fields.push_back(std::move(field));
            expect(TokenKind::Semicolon, "';'");
        }
        expect(TokenKind::RBrace, "'}'");
        return makeStmt(keyword, std::move(node));
    }

    FuncDecl parseFuncRest(bool isExtern = false, bool isAbstract = false, bool generic = false)
    {
        FuncDecl func;
        func.isExtern = isExtern;
        func.isAbstract = isAbstract;
        func.nameAt = here();
        func.name = declaredName("a function name");
        if (generic && check(TokenKind::Lt))
            func.typeParams = parseTypeParams();
        parseSignatureAndBody(func);
        return func;
    }

    void parseSignatureAndBody(FuncDecl &func, bool isConstructor = false)
    {
        func.ret = Type::Void;
        expect(TokenKind::LParen, "'('");
        if (!check(TokenKind::RParen))
        {
            do
            {
                Type type = parseType();
                Pos at = here();
                // Sema declares, and so checks, only the parameters of a body.
                func.params.push_back({type, func.isExtern || func.isAbstract
                                                 ? declaredName("a parameter name")
                                                 : expect(TokenKind::Identifier, "a parameter name").text});
                func.params.back().at = at;
            } while (match(TokenKind::Comma));
        }
        expect(TokenKind::RParen, "')'");
        if (!isConstructor && match(TokenKind::Arrow))
            func.ret = match(TokenKind::TypeVoid) ? Type::Void : parseType();
        if (func.isExtern || func.isAbstract)
            expect(TokenKind::Semicolon, "';'");
        else
            func.body = parseBlock();
    }

    Block parseBlock()
    {
        Level level(*this);
        expect(TokenKind::LBrace, "'{'");
        Block block;
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof))
        {
            size_t start = pos_;
            try
            {
                block.stmts.push_back(parseStatement());
            }
            catch (Abort &)
            {
                synchronize();
                if (pos_ == start && !check(TokenKind::RBrace))
                    advance();
            }
        }
        expect(TokenKind::RBrace, "'}'");
        return block;
    }

    StmtPtr parseStatement()
    {
        const Token &token = peek();
        if (token.kind == TokenKind::KwConst)
        {
            advance();
            StmtPtr decl = parseVarDecl();
            auto &var = std::get<VarDecl>(decl->node);
            var.isConst = true;
            if (!var.init)
                fail(peek(), "a constant needs a value");
            expect(TokenKind::Semicolon, "';'");
            return decl;
        }
        if (startsDeclaration())
        {
            StmtPtr decl = parseVarDecl();
            expect(TokenKind::Semicolon, "';'");
            return decl;
        }
        switch (token.kind)
        {
        case TokenKind::KwIf:
            return parseIf();
        case TokenKind::KwWhile:
            return parseWhile();
        case TokenKind::KwSwitch:
            return parseSwitch();
        case TokenKind::KwFor:
            return parseFor();
        case TokenKind::KwReturn:
            return parseReturn();
        case TokenKind::KwThrow:
        {
            advance();
            Throw node{parseExpression()};
            expect(TokenKind::Semicolon, "';'");
            return makeStmt(token, std::move(node));
        }
        case TokenKind::KwTry:
            return parseTry();
        case TokenKind::KwBreak:
        case TokenKind::KwContinue:
        {
            advance();
            expect(TokenKind::Semicolon, "';'");
            return token.kind == TokenKind::KwBreak ? makeStmt(token, Break{}) : makeStmt(token, Continue{});
        }
        case TokenKind::LBrace:
            return makeStmt(token, parseBlock());
        case TokenKind::KwFunc:
            fail(token, "functions can only be declared at the top level");
        case TokenKind::KwClass:
        case TokenKind::KwInterface:
            fail(token, "classes and interfaces can only be declared at the top level");
        case TokenKind::KwEnum:
            fail(token, "enums can only be declared at the top level");
        case TokenKind::KwImport:
        case TokenKind::KwExport:
        case TokenKind::KwExtern:
            fail(token, "'" + token.text + "' can only be used at the top level");
        default:
        {
            ExprPtr expr = parseExpression();
            expect(TokenKind::Semicolon, "';'");
            return makeStmt(token, ExprStmt{std::move(expr)});
        }
        }
    }

    StmtPtr parseVarDecl()
    {
        const Token &start = peek();
        bool isAuto = match(TokenKind::KwVar);
        Type type = isAuto ? Type::Error : parseType();
        Pos nameAt = here();
        std::string name = expect(TokenKind::Identifier, "a variable name").text;
        ExprPtr init = match(TokenKind::Assign) ? parseExpression() : nullptr;
        if (isAuto && !init)
            fail(peek(), "'var' needs a value to take its type from");
        VarDecl node{type, std::move(name), std::move(init)};
        node.isAuto = isAuto;
        node.nameAt = nameAt;
        return makeStmt(start, std::move(node));
    }

    IfBranch parseBranch()
    {
        expect(TokenKind::LParen, "'('");
        ExprPtr cond = parseExpression();
        expect(TokenKind::RParen, "')'");
        return {std::move(cond), parseBlock()};
    }

    StmtPtr parseIf()
    {
        const Token &keyword = advance();
        If node;
        node.branches.push_back(parseBranch());
        while (match(TokenKind::KwElif))
            node.branches.push_back(parseBranch());
        if (match(TokenKind::KwElse))
            node.otherwise = parseBlock();
        return makeStmt(keyword, std::move(node));
    }

    StmtPtr parseWhile()
    {
        const Token &keyword = advance();
        expect(TokenKind::LParen, "'('");
        ExprPtr cond = parseExpression();
        expect(TokenKind::RParen, "')'");
        return makeStmt(keyword, While{std::move(cond), parseBlock()});
    }

    // True when the header reads `T name in ...`: an `in` before the first ';' or ')'.
    bool startsForEach() const
    {
        int parens = 0;
        for (size_t i = pos_; toks_[i].kind != TokenKind::Semicolon && toks_[i].kind != TokenKind::LBrace &&
                              toks_[i].kind != TokenKind::Eof;
             ++i)
        {
            if (toks_[i].kind == TokenKind::KwIn)
                return true;
            if (toks_[i].kind == TokenKind::LParen)
                ++parens;
            if (toks_[i].kind == TokenKind::RParen && parens-- == 0)
                break;
        }
        return false;
    }

    // for (T x in xs) body  becomes  { var .xs = xs; for (int .i = 0; .i < .xs.len(); .i++) { T x = .xs[.i]; body } }
    // so that `continue` still reaches the step and nothing below the parser needs to know about it.
    StmtPtr parseForEach(const Token &keyword)
    {
        bool isAuto = match(TokenKind::KwVar);
        Type type = isAuto ? Type::Error : parseType();
        Pos nameAt = here();
        std::string name = expect(TokenKind::Identifier, "a variable name").text;
        expect(TokenKind::KwIn, "'in'");
        ExprPtr collection = parseExpression();
        expect(TokenKind::RParen, "')'");

        std::string id = std::to_string(forEachCount_++);
        std::string items = ".items" + id, index = ".index" + id;
        auto ident = [&](const std::string &n) { return makeExpr(keyword, Ident{n, ""}); };

        VarDecl list{Type::Error, items, std::move(collection)};
        list.isAuto = true;
        Call length{"len", {}, true, false, ""};
        length.args.push_back(ident(items));

        For loop;
        loop.init = makeStmt(keyword, VarDecl{Type::Int, index, makeExpr(keyword, IntLit{0})});
        loop.cond = makeExpr(keyword, Binary{TokenKind::Lt, ident(index), makeExpr(keyword, std::move(length))});
        loop.step = makeExpr(keyword, IncDec{TokenKind::PlusPlus, ident(index)});
        VarDecl element{type, name, makeExpr(keyword, Index{ident(items), ident(index)})};
        element.isAuto = isAuto;
        element.nameAt = nameAt;
        loop.body.stmts.push_back(makeStmt(keyword, std::move(element)));
        Block body = parseBlock();
        for (StmtPtr &stmt : body.stmts)
            loop.body.stmts.push_back(std::move(stmt));

        Block outer;
        outer.stmts.push_back(makeStmt(keyword, std::move(list)));
        outer.stmts.push_back(makeStmt(keyword, std::move(loop)));
        return makeStmt(keyword, std::move(outer));
    }

    StmtPtr parseFor()
    {
        const Token &keyword = advance();
        expect(TokenKind::LParen, "'('");
        if (startsForEach())
            return parseForEach(keyword);
        For node;
        if (!check(TokenKind::Semicolon))
        {
            if (startsDeclaration())
            {
                node.init = parseVarDecl();
            }
            else
            {
                const Token &start = peek();
                node.init = makeStmt(start, ExprStmt{parseExpression()});
            }
        }
        expect(TokenKind::Semicolon, "';'");
        if (!check(TokenKind::Semicolon))
            node.cond = parseExpression();
        expect(TokenKind::Semicolon, "';'");
        if (!check(TokenKind::RParen))
            node.step = parseExpression();
        expect(TokenKind::RParen, "')'");
        node.body = parseBlock();
        return makeStmt(keyword, std::move(node));
    }

    StmtPtr parseTry()
    {
        const Token &keyword = advance();
        Try node{parseBlock(), {}, {}};
        while (match(TokenKind::KwCatch))
        {
            expect(TokenKind::LParen, "'('");
            Type type = parseType();
            Pos nameAt = here();
            std::string name = expect(TokenKind::Identifier, "a variable name").text;
            expect(TokenKind::RParen, "')'");
            node.handlers.push_back(CatchClause{type, name, parseBlock()});
            node.handlers.back().nameAt = nameAt;
        }
        if (match(TokenKind::KwFinally))
            node.finallyBody = parseBlock();
        if (node.handlers.empty() && !node.finallyBody)
            fail(peek(), "'try' needs a 'catch' or a 'finally' block");
        return makeStmt(keyword, std::move(node));
    }

    StmtPtr parseReturn()
    {
        const Token &keyword = advance();
        Return node;
        if (!check(TokenKind::Semicolon))
            node.value = parseExpression();
        expect(TokenKind::Semicolon, "';'");
        return makeStmt(keyword, std::move(node));
    }

    // Pratt loop: keep absorbing operators whose binding power is at least minBp.
    ExprPtr parseExpression(int minBp = 0)
    {
        Level level(*this);
        if (startsLambda())
            return parseLambda();
        ExprPtr lhs = parsePrefix();
        for (;;)
        {
            const Token &op = peek();
            auto info = infixInfo(op.kind);
            if (!info || info->lbp < minBp)
                break;
            advance();
            wrap();
            ExprPtr rhs = parseExpression(info->rightAssoc ? info->lbp : info->lbp + 1);
            if (isAssignOp(op.kind))
            {
                if (!isAssignable(*lhs))
                    fail(op, "left side of '" + op.text + "' must be a variable or an element");
                lhs = makeExpr(op, Assign{op.kind, std::move(lhs), std::move(rhs)});
            }
            else
            {
                lhs = makeExpr(op, Binary{op.kind, std::move(lhs), std::move(rhs)});
            }
        }
        return lhs;
    }

    // '(' whose matching ')' is followed by '=>'.
    bool startsLambda() const
    {
        if (!check(TokenKind::LParen))
            return false;
        int depth = 0;
        for (size_t i = pos_; toks_[i].kind != TokenKind::Eof; ++i)
        {
            if (toks_[i].kind == TokenKind::LParen)
                ++depth;
            else if (toks_[i].kind == TokenKind::RParen && --depth == 0)
                return toks_[i + 1].kind == TokenKind::FatArrow;
        }
        return false;
    }

    ExprPtr parseLambda()
    {
        const Token &open = advance();
        Lambda node;
        if (!check(TokenKind::RParen))
        {
            do
            {
                TokenKind next = check(TokenKind::Identifier) ? toks_[pos_ + 1].kind : TokenKind::Eof;
                bool untyped = next == TokenKind::Comma || next == TokenKind::RParen;
                Type type = untyped ? Type::Error : parseType();
                Pos at = here();
                node.params.push_back({type, expect(TokenKind::Identifier, "a parameter name").text});
                node.params.back().at = at;
            } while (match(TokenKind::Comma));
        }
        expect(TokenKind::RParen, "')'");
        expect(TokenKind::FatArrow, "'=>'");
        if (check(TokenKind::LBrace))
            node.body = parseBlock();
        else
            node.value = parseExpression();
        return makeExpr(open, std::move(node));
    }

    ExprPtr parsePrefix()
    {
        const Token &token = peek();
        if (token.kind == TokenKind::Minus || token.kind == TokenKind::Bang || token.kind == TokenKind::Tilde)
        {
            advance();
            return makeExpr(token, Unary{token.kind, parseExpression(UnaryBp)});
        }
        return parsePostfix();
    }

    ExprPtr parsePostfix()
    {
        ExprPtr expr = parsePrimary();
        for (;;)
        {
            std::vector<Type> typeArgs;
            if (check(TokenKind::Lt) && std::holds_alternative<Ident>(expr->node))
                tryTypeArgs(typeArgs, TokenKind::LParen);
            const Token &token = peek();
            if (token.kind == TokenKind::LParen || token.kind == TokenKind::Dot ||
                token.kind == TokenKind::QuestionDot || token.kind == TokenKind::LBracket ||
                token.kind == TokenKind::PlusPlus || token.kind == TokenKind::MinusMinus)
                wrap();
            if (token.kind == TokenKind::LParen)
            {
                auto *callee = std::get_if<Ident>(&expr->node);
                advance();
                int line = expr->line, col = expr->col;
                Call call{callee ? callee->name : "", {}, false, false, ""};
                if (!callee)
                    call.target = std::move(expr);
                call.typeArgs = std::move(typeArgs);
                if (!check(TokenKind::RParen))
                {
                    do
                    {
                        call.args.push_back(parseExpression());
                    } while (match(TokenKind::Comma));
                }
                expect(TokenKind::RParen, "')'");
                expr = makeExpr(line, col, std::move(call));
            }
            else if (token.kind == TokenKind::Dot || token.kind == TokenKind::QuestionDot)
            {
                advance();
                bool optional = token.kind == TokenKind::QuestionDot;
                const Token &name = expect(TokenKind::Identifier, "a field or method name");
                int line = expr->line, col = expr->col;
                if (!match(TokenKind::LParen))
                {
                    Member member{std::move(expr), name.text};
                    member.optional = optional;
                    member.nameAt = {name.line, name.col};
                    expr = makeExpr(line, col, std::move(member));
                    continue;
                }
                Call call{name.text, {}, true, false, ""};
                call.optional = optional;
                call.nameAt = {name.line, name.col};
                call.args.push_back(std::move(expr));
                if (!check(TokenKind::RParen))
                {
                    do
                    {
                        call.args.push_back(parseExpression());
                    } while (match(TokenKind::Comma));
                }
                expect(TokenKind::RParen, "')'");
                expr = makeExpr(line, col, std::move(call));
            }
            else if (token.kind == TokenKind::LBracket)
            {
                advance();
                ExprPtr index = parseExpression();
                expect(TokenKind::RBracket, "']'");
                int line = expr->line, col = expr->col;
                expr = makeExpr(line, col, Index{std::move(expr), std::move(index)});
            }
            else if (token.kind == TokenKind::PlusPlus || token.kind == TokenKind::MinusMinus)
            {
                if (!isAssignable(*expr))
                    fail(token, "operand of '" + token.text + "' must be a variable or an element");
                advance();
                int line = expr->line, col = expr->col;
                expr = makeExpr(line, col, IncDec{token.kind, std::move(expr)});
            }
            else
            {
                return expr;
            }
        }
    }

    // Name { } or Name { field: ...: only these shapes, so a block after an expression is never mistaken for one.
    bool classBodyAt(size_t i) const
    {
        if (toks_[i].kind != TokenKind::LBrace)
            return false;
        return toks_[i + 1].kind == TokenKind::RBrace ||
               (toks_[i + 1].kind == TokenKind::Identifier && toks_[i + 2].kind == TokenKind::Colon);
    }

    // At the '{' of a class literal.
    ExprPtr parseClassLiteral(const Token &name, std::vector<Type> typeArgs)
    {
        advance();
        ClassLit node{name.text, {}, std::move(typeArgs)};
        if (!check(TokenKind::RBrace))
        {
            do
            {
                const Token &field = expect(TokenKind::Identifier, "a field name");
                expect(TokenKind::Colon, "':'");
                node.fields.push_back({field.text, parseExpression(), field.line, field.col});
            } while (match(TokenKind::Comma));
        }
        expect(TokenKind::RBrace, "'}'");
        return makeExpr(name, std::move(node));
    }

    ExprPtr parseTemplate()
    {
        const Token &start = advance();
        Template node;
        while (!check(TokenKind::TemplateEnd))
        {
            const Token &token = peek();
            if (match(TokenKind::TemplateText))
            {
                node.parts.push_back(makeExpr(token, StringLit{token.text}));
            }
            else if (match(TokenKind::TemplateExprStart))
            {
                node.parts.push_back(parseExpression());
                expect(TokenKind::TemplateExprEnd, "'}'");
            }
            else
            {
                fail(token, "unexpected " + describe(token) + " in a template literal");
            }
        }
        advance();
        return makeExpr(start, std::move(node));
    }

    ExprPtr parseSwitchExpr()
    {
        const Token &keyword = advance();
        expect(TokenKind::LParen, "'('");
        SwitchExpr node;
        node.subject = parseExpression();
        expect(TokenKind::RParen, "')'");
        expect(TokenKind::LBrace, "'{'");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof))
        {
            SwitchValueArm arm;
            if (match(TokenKind::KwDefault))
                arm.isElse = true;
            else
            {
                expect(TokenKind::KwCase, "'case' or 'default'");
                do
                {
                    arm.patterns.push_back(parseExpression());
                } while (match(TokenKind::Comma));
            }
            expect(TokenKind::Colon, "':'");
            arm.value = parseExpression();
            bool afterElse = !node.arms.empty() && node.arms.back().isElse;
            node.arms.push_back(std::move(arm));
            if (afterElse)
                fail(peek(), "'default' must be the last case of a switch");
            if (!match(TokenKind::Comma))
                break;
        }
        expect(TokenKind::RBrace, "'}'");
        return makeExpr(keyword, std::move(node));
    }

    ExprPtr parsePrimary()
    {
        const Token &token = peek();
        switch (token.kind)
        {
        case TokenKind::KwSwitch:
            return parseSwitchExpr();
        case TokenKind::IntLiteral:
            advance();
            try
            {
                return makeExpr(token, IntLit{intLiteralValue(token.text)});
            }
            catch (const std::out_of_range &)
            {
                fail(token, "integer literal is too large");
            }
        case TokenKind::FloatLiteral:
        {
            advance();
            // A value too small for a float rounds towards zero; std::stod would throw for it.
            double value = std::strtod(token.text.c_str(), nullptr);
            if (std::isinf(value))
                fail(token, "float literal is too large");
            return makeExpr(token, FloatLit{value});
        }
        case TokenKind::StringLiteral:
            advance();
            return makeExpr(token, StringLit{token.text});
        case TokenKind::TemplateStart:
            return parseTemplate();
        case TokenKind::LBracket:
        {
            advance();
            ArrayLit literal;
            if (!check(TokenKind::RBracket))
            {
                do
                {
                    literal.elems.push_back(parseExpression());
                } while (match(TokenKind::Comma));
            }
            expect(TokenKind::RBracket, "']'");
            return makeExpr(token, std::move(literal));
        }
        case TokenKind::CharLiteral:
            advance();
            {
                size_t size;
                return makeExpr(token, CharLit{decodeUtf8(token.text, 0, size)});
            }
        case TokenKind::KwTrue:
        case TokenKind::KwFalse:
            advance();
            return makeExpr(token, BoolLit{token.kind == TokenKind::KwTrue});
        case TokenKind::KwNull:
            advance();
            return makeExpr(token, NullLit{});
        case TokenKind::KwSuper:
        {
            advance();
            if (match(TokenKind::Dot))
            {
                const Token &name = expect(TokenKind::Identifier, "a method name");
                Call call{name.text, {}, true, true, ""};
                call.args.push_back(makeExpr(token, Ident{"this", ""}));
                expect(TokenKind::LParen, "'('");
                if (!check(TokenKind::RParen))
                {
                    do
                    {
                        call.args.push_back(parseExpression());
                    } while (match(TokenKind::Comma));
                }
                expect(TokenKind::RParen, "')'");
                return makeExpr(token, std::move(call));
            }
            SuperCall node;
            expect(TokenKind::LParen, "'(' or '.' after 'super'");
            if (!check(TokenKind::RParen))
            {
                do
                {
                    node.args.push_back(parseExpression());
                } while (match(TokenKind::Comma));
            }
            expect(TokenKind::RParen, "')'");
            return makeExpr(token, std::move(node));
        }
        case TokenKind::KwNew:
        {
            advance();
            Pos nameAt = here();
            New node{expect(TokenKind::Identifier, "a class name").text, {}};
            node.nameAt = nameAt;
            if (check(TokenKind::Lt))
                node.typeArgs = parseTypeArgs();
            expect(TokenKind::LParen, "'('");
            if (!check(TokenKind::RParen))
            {
                do
                {
                    node.args.push_back(parseExpression());
                } while (match(TokenKind::Comma));
            }
            expect(TokenKind::RParen, "')'");
            return makeExpr(token, std::move(node));
        }
        case TokenKind::Identifier:
            if (classBodyAt(pos_ + 1))
            {
                advance();
                return parseClassLiteral(token, {});
            }
            if (toks_[pos_ + 1].kind == TokenKind::Lt)
            {
                Mark start = mark();
                advance();
                std::vector<Type> args;
                if (tryTypeArgs(args, TokenKind::LBrace) && classBodyAt(pos_))
                    return parseClassLiteral(token, std::move(args));
                reset(start);
            }
            advance();
            return makeExpr(token, Ident{token.text, ""});
        case TokenKind::LParen:
        {
            advance();
            ExprPtr inner = parseExpression();
            expect(TokenKind::RParen, "')'");
            return inner;
        }
        default:
            fail(token, "expected an expression but found " + describe(token));
        }
    }
};

} // namespace

ParseResult parse(const std::vector<Token> &tokens)
{
    return Parser(tokens).run();
}
