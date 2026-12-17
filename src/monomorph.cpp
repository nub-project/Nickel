#include "monomorph.hpp"

#include <stdexcept>
#include <unordered_map>

namespace
{

constexpr int maxDepth = 32;

template <class N> N copyNode(const N &n);

ExprPtr copyExpr(const ExprPtr &e)
{
    if (!e)
        return nullptr;
    auto out = std::make_unique<Expr>(Expr{IntLit{0}, e->line, e->col, e->type});
    out->node = std::visit([](const auto &n) -> decltype(out->node) { return copyNode(n); }, e->node);
    return out;
}

std::vector<ExprPtr> copyExprs(const std::vector<ExprPtr> &list)
{
    std::vector<ExprPtr> out;
    for (const ExprPtr &e : list)
        out.push_back(copyExpr(e));
    return out;
}

template <class N> N copyNode(const N &n)
{
    if constexpr (std::is_same_v<N, Unary>)
        return {n.op, copyExpr(n.operand)};
    else if constexpr (std::is_same_v<N, Binary>)
        return {n.op, copyExpr(n.lhs), copyExpr(n.rhs)};
    else if constexpr (std::is_same_v<N, Assign>)
        return {n.op, copyExpr(n.target), copyExpr(n.value)};
    else if constexpr (std::is_same_v<N, IncDec>)
        return {n.op, copyExpr(n.target)};
    else if constexpr (std::is_same_v<N, Template>)
        return {copyExprs(n.parts)};
    else if constexpr (std::is_same_v<N, ArrayLit>)
        return {copyExprs(n.elems)};
    else if constexpr (std::is_same_v<N, Index>)
        return {copyExpr(n.base), copyExpr(n.index)};
    else if constexpr (std::is_same_v<N, Member>)
        return {copyExpr(n.base), n.name, n.enumValue, n.optional, n.staticSymbol};
    else if constexpr (std::is_same_v<N, ClassLit>)
    {
        ClassLit out{n.name, {}, n.typeArgs};
        for (const FieldInit &f : n.fields)
            out.fields.push_back({f.name, copyExpr(f.value), f.line, f.col});
        return out;
    }
    else if constexpr (std::is_same_v<N, SuperCall>)
        return {copyExprs(n.args), n.ctor};
    else if constexpr (std::is_same_v<N, New>)
        return {n.name, copyExprs(n.args), n.ctor, n.typeArgs};
    else if constexpr (std::is_same_v<N, Call>)
        return {n.callee, copyExprs(n.args), n.method, n.isSuper, n.symbol, n.optional, n.typeArgs};
    else if constexpr (std::is_same_v<N, SwitchExpr>)
    {
        SwitchExpr out{copyExpr(n.subject), {}};
        for (const SwitchValueArm &arm : n.arms)
            out.arms.push_back({copyExprs(arm.patterns), arm.isElse, copyExpr(arm.value)});
        return out;
    }
    else
        return n;
}

Block copyBlock(const Block &b);

StmtPtr copyStmt(const StmtPtr &s)
{
    if (!s)
        return nullptr;
    auto out = std::make_unique<Stmt>(Stmt{Break{}, s->line, s->col});
    out->node = std::visit(
        [](const auto &n) -> decltype(out->node)
        {
            using N = std::decay_t<decltype(n)>;
            if constexpr (std::is_same_v<N, VarDecl>)
                return VarDecl{n.type, n.name, copyExpr(n.init), n.isConst, n.exported, n.isAuto};
            else if constexpr (std::is_same_v<N, ExprStmt>)
                return ExprStmt{copyExpr(n.expr)};
            else if constexpr (std::is_same_v<N, If>)
            {
                If out;
                for (const IfBranch &b : n.branches)
                    out.branches.push_back({copyExpr(b.cond), copyBlock(b.body)});
                if (n.otherwise)
                    out.otherwise = copyBlock(*n.otherwise);
                return out;
            }
            else if constexpr (std::is_same_v<N, While>)
                return While{copyExpr(n.cond), copyBlock(n.body)};
            else if constexpr (std::is_same_v<N, For>)
                return For{copyStmt(n.init), copyExpr(n.cond), copyExpr(n.step), copyBlock(n.body)};
            else if constexpr (std::is_same_v<N, Return>)
                return Return{copyExpr(n.value)};
            else if constexpr (std::is_same_v<N, Break> || std::is_same_v<N, Continue>)
                return n;
            else if constexpr (std::is_same_v<N, Throw>)
                return Throw{copyExpr(n.value)};
            else if constexpr (std::is_same_v<N, Try>)
            {
                Try out;
                out.body = copyBlock(n.body);
                for (const CatchClause &c : n.handlers)
                    out.handlers.push_back({c.type, c.name, copyBlock(c.body)});
                if (n.finallyBody)
                    out.finallyBody = copyBlock(*n.finallyBody);
                return out;
            }
            else if constexpr (std::is_same_v<N, Block>)
                return copyBlock(n);
            else if constexpr (std::is_same_v<N, Switch>)
            {
                Switch out{copyExpr(n.subject), {}, n.exhaustive};
                for (const SwitchArm &a : n.arms)
                    out.arms.push_back({copyExprs(a.patterns), a.isElse, copyBlock(a.body)});
                return out;
            }
            else
                throw std::logic_error("declaration inside a generic function body");
        },
        s->node);
    return out;
}

Block copyBlock(const Block &b)
{
    Block out;
    for (const StmtPtr &s : b.stmts)
        out.stmts.push_back(copyStmt(s));
    return out;
}

FuncDecl copyFunc(const FuncDecl &f)
{
    FuncDecl out;
    out.name = f.name;
    out.typeParams = f.typeParams;
    out.params = f.params;
    out.ret = f.ret;
    out.body = copyBlock(f.body);
    out.exported = f.exported;
    return out;
}

std::string sanitized(const std::string &text)
{
    std::string out;
    for (char c : text)
        out += std::isalnum(static_cast<unsigned char>(c)) || c == '.' ? c : '_';
    return out;
}

class Monomorphizer
{
  public:
    explicit Monomorphizer(Project &project) : project_(project) {}

    std::vector<Diagnostic> run()
    {
        for (size_t m = 0; m < project_.modules.size(); ++m)
            for (const StmtPtr &item : project_.modules[m].program.items)
                if (auto *func = std::get_if<FuncDecl>(&item->node))
                    generics_[project_.modules[m].prefix + func->name] = {m, func};
        for (Module &mod : project_.modules)
        {
            file_ = mod.path;
            size_t count = mod.program.items.size(); // instances appended meanwhile are already finished
            for (size_t i = 0; i < count; ++i)
                visitItem(*mod.program.items[i]);
        }
        return std::move(errors_);
    }

  private:
    struct Generic
    {
        size_t module;
        FuncDecl *decl;
    };
    Project &project_;
    std::unordered_map<std::string, Generic> generics_;
    std::unordered_map<std::string, std::string> instances_; // symbol and type arguments -> instance symbol
    std::vector<Diagnostic> errors_;
    const Bindings *bound_ = nullptr;
    std::string file_;
    int depth_ = 0;

    void visitItem(Stmt &item)
    {
        if (auto *func = std::get_if<FuncDecl>(&item.node))
        {
            if (func->typeParams.empty())
                visitBlock(func->body);
        }
        else if (auto *cls = std::get_if<ClassDecl>(&item.node))
        {
            for (FuncDecl &ctor : cls->constructors)
                visitBlock(ctor.body);
            for (FuncDecl &method : cls->methods)
                visitBlock(method.body);
            for (StaticField &field : cls->staticFields)
                visitExpr(field.init);
        }
        else
            visitStmt(item);
    }

    void visitBlock(Block &b)
    {
        for (StmtPtr &s : b.stmts)
            visitStmt(*s);
    }

    void visitExprs(std::vector<ExprPtr> &list)
    {
        for (ExprPtr &e : list)
            visitExpr(e);
    }

    void visitType(Type &t)
    {
        if (bound_)
            t = substitute(t, *bound_);
    }

    void visitStmt(Stmt &s)
    {
        std::visit(
            [&](auto &n)
            {
                using N = std::decay_t<decltype(n)>;
                if constexpr (std::is_same_v<N, VarDecl>)
                {
                    visitType(n.type);
                    visitExpr(n.init);
                }
                else if constexpr (std::is_same_v<N, ExprStmt>)
                    visitExpr(n.expr);
                else if constexpr (std::is_same_v<N, If>)
                {
                    for (IfBranch &b : n.branches)
                    {
                        visitExpr(b.cond);
                        visitBlock(b.body);
                    }
                    if (n.otherwise)
                        visitBlock(*n.otherwise);
                }
                else if constexpr (std::is_same_v<N, While>)
                {
                    visitExpr(n.cond);
                    visitBlock(n.body);
                }
                else if constexpr (std::is_same_v<N, For>)
                {
                    if (n.init)
                        visitStmt(*n.init);
                    visitExpr(n.cond);
                    visitExpr(n.step);
                    visitBlock(n.body);
                }
                else if constexpr (std::is_same_v<N, Return>)
                    visitExpr(n.value);
                else if constexpr (std::is_same_v<N, Throw>)
                    visitExpr(n.value);
                else if constexpr (std::is_same_v<N, Try>)
                {
                    visitBlock(n.body);
                    for (CatchClause &c : n.handlers)
                    {
                        visitType(c.type);
                        visitBlock(c.body);
                    }
                    if (n.finallyBody)
                        visitBlock(*n.finallyBody);
                }
                else if constexpr (std::is_same_v<N, Block>)
                    visitBlock(n);
                else if constexpr (std::is_same_v<N, Switch>)
                {
                    visitExpr(n.subject);
                    for (SwitchArm &a : n.arms)
                    {
                        visitExprs(a.patterns);
                        visitBlock(a.body);
                    }
                }
            },
            s.node);
    }

    void visitExpr(ExprPtr &ptr)
    {
        if (!ptr)
            return;
        Expr &e = *ptr;
        visitType(e.type);
        std::visit(
            [&](auto &n)
            {
                using N = std::decay_t<decltype(n)>;
                if constexpr (std::is_same_v<N, Unary>)
                    visitExpr(n.operand);
                else if constexpr (std::is_same_v<N, Binary>)
                {
                    visitExpr(n.lhs);
                    visitExpr(n.rhs);
                }
                else if constexpr (std::is_same_v<N, Assign>)
                {
                    visitExpr(n.target);
                    visitExpr(n.value);
                }
                else if constexpr (std::is_same_v<N, IncDec>)
                    visitExpr(n.target);
                else if constexpr (std::is_same_v<N, Template>)
                    visitExprs(n.parts);
                else if constexpr (std::is_same_v<N, ArrayLit>)
                    visitExprs(n.elems);
                else if constexpr (std::is_same_v<N, Index>)
                {
                    visitExpr(n.base);
                    visitExpr(n.index);
                }
                else if constexpr (std::is_same_v<N, Member>)
                    visitExpr(n.base);
                else if constexpr (std::is_same_v<N, ClassLit>)
                {
                    for (FieldInit &f : n.fields)
                        visitExpr(f.value);
                }
                else if constexpr (std::is_same_v<N, SuperCall> || std::is_same_v<N, New>)
                    visitExprs(n.args);
                else if constexpr (std::is_same_v<N, Call>)
                {
                    visitExprs(n.args);
                    for (Type &t : n.typeArgs)
                        visitType(t);
                    if (!n.typeArgs.empty())
                        instantiate(n, e);
                }
                else if constexpr (std::is_same_v<N, SwitchExpr>)
                {
                    visitExpr(n.subject);
                    for (SwitchValueArm &a : n.arms)
                    {
                        visitExprs(a.patterns);
                        visitExpr(a.value);
                    }
                }
            },
            e.node);
    }

    void instantiate(Call &call, const Expr &at)
    {
        auto generic = generics_.find(call.symbol);
        if (generic == generics_.end())
            return;
        std::string key = call.symbol + "<";
        for (const Type &t : call.typeArgs)
            key += typeName(t) + ",";
        auto known = instances_.find(key);
        if (known == instances_.end())
        {
            if (depth_ + 1 > maxDepth)
            {
                errors_.push_back({at.line, at.col, "generic instantiation too deep", file_});
                return;
            }
            Module &mod = project_.modules[generic->second.module];
            const FuncDecl &source = *generic->second.decl;
            std::string name = source.name + "$";
            for (const Type &t : call.typeArgs)
                name += sanitized(typeName(t)) + "$";
            name += std::to_string(instances_.size());
            known = instances_.emplace(key, mod.prefix + name).first;

            Bindings bindings;
            for (size_t i = 0; i < source.typeParams.size(); ++i)
                bindings[source.typeParams[i].name] = call.typeArgs[i];
            FuncDecl copy = copyFunc(source);
            copy.name = name;
            copy.typeParams.clear();
            for (Param &p : copy.params)
                p.type = substitute(p.type, bindings);
            copy.ret = substitute(copy.ret, bindings);
            auto item = std::make_unique<Stmt>(Stmt{std::move(copy), 0, 0});
            FuncDecl &made = std::get<FuncDecl>(item->node);
            mod.program.items.push_back(std::move(item));

            const Bindings *savedBound = bound_;
            std::string savedFile = file_;
            bound_ = &bindings;
            file_ = mod.path;
            ++depth_;
            visitBlock(made.body);
            --depth_;
            bound_ = savedBound;
            file_ = savedFile;
        }
        call.symbol = known->second;
        call.typeArgs.clear();
    }
};

} // namespace

std::vector<Diagnostic> monomorphize(Project &project)
{
    return Monomorphizer(project).run();
}
