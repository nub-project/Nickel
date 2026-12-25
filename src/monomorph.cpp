#include "monomorph.hpp"

#include <deque>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace
{

constexpr int maxDepth = 32;

Block copyBlock(const Block &b);
ExprPtr copyExpr(const ExprPtr &e);
std::vector<ExprPtr> copyExprs(const std::vector<ExprPtr> &list);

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
        return {n.callee, copyExprs(n.args), n.method, n.isSuper, n.symbol, n.optional, n.typeArgs, copyExpr(n.target)};
    else if constexpr (std::is_same_v<N, SwitchExpr>)
    {
        SwitchExpr out{copyExpr(n.subject), {}};
        for (const SwitchValueArm &arm : n.arms)
            out.arms.push_back({copyExprs(arm.patterns), arm.isElse, copyExpr(arm.value)});
        return out;
    }
    else if constexpr (std::is_same_v<N, Lambda>)
        return {n.params, copyExpr(n.value), copyBlock(n.body), n.captures};
    else
        return n;
}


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
                return VarDecl{n.type, n.name, copyExpr(n.init), n.isConst, n.exported, n.isAuto, n.captured};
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
                    out.handlers.push_back({c.type, c.name, copyBlock(c.body), c.captured});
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
    out.isExtern = f.isExtern;
    out.access = f.access;
    out.isOverride = f.isOverride;
    out.isFinal = f.isFinal;
    out.isStatic = f.isStatic;
    out.isAbstract = f.isAbstract;
    out.capturesThis = f.capturesThis;
    return out;
}

ClassDecl copyClass(const ClassDecl &c)
{
    ClassDecl out;
    out.name = c.name;
    out.fields = c.fields;
    for (const StaticField &f : c.staticFields)
        out.staticFields.push_back({f.field, copyExpr(f.init)});
    for (const FuncDecl &m : c.methods)
        out.methods.push_back(copyFunc(m));
    for (const FuncDecl &m : c.constructors)
        out.constructors.push_back(copyFunc(m));
    out.base = c.base;
    out.interfaces = c.interfaces;
    out.baseArgs = c.baseArgs;
    out.interfaceArgs = c.interfaceArgs;
    out.isInterface = c.isInterface;
    out.isStruct = c.isStruct;
    out.isAbstract = c.isAbstract;
    out.isFinal = c.isFinal;
    out.exported = c.exported;
    return out;
}

std::string sanitized(const std::string &text, bool keepDots = true)
{
    std::string out;
    for (char c : text)
        out += std::isalnum(static_cast<unsigned char>(c)) || (c == '.' && keepDots) ? c : '_';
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
                else if (auto *cls = std::get_if<ClassDecl>(&item->node))
                {
                    std::string name = project_.modules[m].prefix + cls->name;
                    decls_[name] = cls;
                    if (!cls->typeParams.empty())
                        genericClasses_[name] = {m, cls, item.get()};
                }
        std::vector<size_t> counts; // instances appended meanwhile are already finished
        for (Module &mod : project_.modules)
            counts.push_back(mod.program.items.size());
        for (size_t m = 0; m < project_.modules.size(); ++m)
        {
            Module &mod = project_.modules[m];
            file_ = mod.path;
            for (size_t i = 0; i < counts[m]; ++i)
                if (auto *cls = std::get_if<ClassDecl>(&mod.program.items[i]->node); cls && cls->typeParams.empty())
                    rewriteHeader(*cls, nullptr);
        }
        for (size_t m = 0; m < project_.modules.size(); ++m)
        {
            Module &mod = project_.modules[m];
            file_ = mod.path;
            for (size_t i = 0; i < counts[m]; ++i)
                visitItem(*mod.program.items[i], mod.prefix);
        }
        for (size_t i = 0; i < pending_.size(); ++i)
            finishInstance(pending_[i]);
        placeInstances();
        return std::move(errors_);
    }

  private:
    struct Generic
    {
        size_t module;
        FuncDecl *decl;
    };
    struct GenericClass
    {
        size_t module;
        ClassDecl *decl;
        Stmt *item;
    };
    struct Pending
    {
        ClassDecl *decl;
        std::string name;
        size_t module;
        Bindings bindings;
        int depth;
    };
    struct Placement
    {
        size_t module;
        Stmt *generic;
        Stmt *instance;
    };
    Project &project_;
    std::unordered_map<std::string, Generic> generics_;
    std::unordered_map<std::string, GenericClass> genericClasses_;
    std::unordered_map<std::string, ClassDecl *> decls_; // every class by program-wide name, instances included
    std::unordered_map<std::string, std::string> origins_; // instance -> program-wide name of its generic class
    std::unordered_map<std::string, std::string> classInstances_;
    std::deque<Pending> pending_;
    std::vector<Placement> placements_;
    std::string currentClass_; // program-wide name of the class whose members are being visited
    std::unordered_map<std::string, std::string> instances_; // symbol and type arguments -> instance symbol
    std::vector<Diagnostic> errors_;
    const Bindings *bound_ = nullptr;
    std::string file_;
    int depth_ = 0;

    void visitFunc(FuncDecl &f)
    {
        for (Param &p : f.params)
            visitType(p.type);
        visitType(f.ret);
        visitBlock(f.body);
    }

    void visitItem(Stmt &item, const std::string &prefix)
    {
        if (auto *func = std::get_if<FuncDecl>(&item.node))
        {
            if (func->typeParams.empty())
                visitFunc(*func);
        }
        else if (auto *cls = std::get_if<ClassDecl>(&item.node))
        {
            if (!cls->typeParams.empty())
                return;
            currentClass_ = prefix + cls->name;
            visitMembers(*cls);
            currentClass_.clear();
        }
        else
            visitStmt(item);
    }

    void visitMembers(ClassDecl &cls)
    {
        for (Param &field : cls.fields)
            visitType(field.type);
        for (StaticField &field : cls.staticFields)
        {
            visitType(field.field.type);
            visitExpr(field.init);
        }
        for (FuncDecl &ctor : cls.constructors)
            visitFunc(ctor);
        for (FuncDecl &method : cls.methods)
            visitFunc(method);
    }

    // The base class and interfaces written with type arguments become the names of their instances.
    void rewriteHeader(ClassDecl &cls, const Bindings *bound)
    {
        auto named = [&](const std::string &name, const std::vector<Type> &args)
        {
            Type t = Type::classType(name);
            for (const Type &a : args)
                t.args.push_back(bound ? substitute(a, *bound) : a);
            rewrite(t);
            return t.name;
        };
        if (!cls.base.empty())
            cls.base = named(cls.base, cls.baseArgs);
        for (size_t i = 0; i < cls.interfaces.size(); ++i)
            cls.interfaces[i] = named(cls.interfaces[i], i < cls.interfaceArgs.size() ? cls.interfaceArgs[i] : std::vector<Type>{});
        cls.baseArgs.clear();
        cls.interfaceArgs.clear();
    }

    // Replaces every generic class type by the type of its instance for these arguments.
    void rewrite(Type &t)
    {
        if (t.elem)
        {
            Type inner = *t.elem;
            rewrite(inner);
            t.elem = std::make_shared<const Type>(std::move(inner));
        }
        if (t.kind == TypeKind::Function)
            for (Type &a : t.args)
                rewrite(a);
        if ((t.kind == TypeKind::Class || t.kind == TypeKind::Struct) && !t.args.empty())
        {
            for (Type &a : t.args)
                rewrite(a);
            t.name = instantiateClass(t);
            t.args.clear();
        }
    }

    std::string instantiateClass(const Type &t)
    {
        auto generic = genericClasses_.find(t.name);
        if (generic == genericClasses_.end())
            return t.name;
        std::string key = t.name + "<";
        for (const Type &a : t.args)
            key += typeName(a) + ",";
        if (auto known = classInstances_.find(key); known != classInstances_.end())
            return known->second;
        if (depth_ + 1 > maxDepth)
        {
            const TypeParam &at = generic->second.decl->typeParams[0];
            errors_.push_back({at.line, at.col, "generic instantiation too deep", file_});
            return t.name;
        }
        Module &mod = project_.modules[generic->second.module];
        const ClassDecl &source = *generic->second.decl;
        std::string shortName = source.name + "$";
        for (const Type &a : t.args)
            shortName += sanitized(typeName(a), false) + "$";
        shortName += std::to_string(classInstances_.size());
        std::string name = mod.prefix + shortName;
        classInstances_.emplace(key, name);

        Pending pending{nullptr, name, generic->second.module, {}, depth_ + 1};
        for (size_t i = 0; i < source.typeParams.size(); ++i)
            pending.bindings[source.typeParams[i].name] = t.args[i];
        ClassDecl copy = copyClass(source);
        copy.name = shortName;
        auto item = std::make_unique<Stmt>(Stmt{std::move(copy), 0, 0});
        ClassDecl &made = std::get<ClassDecl>(item->node);
        placements_.push_back({generic->second.module, generic->second.item, item.get()});
        mod.program.items.push_back(std::move(item));
        decls_[name] = &made;
        origins_[name] = t.name;
        pending.decl = &made;

        const Bindings *savedBound = bound_;
        std::string savedFile = file_;
        bound_ = &pending.bindings;
        file_ = mod.path;
        ++depth_;
        rewriteHeader(made, bound_);
        for (Param &field : made.fields)
            visitType(field.type);
        for (StaticField &field : made.staticFields)
            visitType(field.field.type);
        for (auto *group : {&made.constructors, &made.methods})
            for (FuncDecl &f : *group)
            {
                for (Param &p : f.params)
                    visitType(p.type);
                visitType(f.ret);
            }
        --depth_;
        bound_ = savedBound;
        file_ = savedFile;
        pending_.push_back(std::move(pending));
        return name;
    }

    void finishInstance(Pending &p)
    {
        const Bindings *savedBound = bound_;
        std::string savedFile = file_;
        std::string savedClass = currentClass_;
        bound_ = &p.bindings;
        file_ = project_.modules[p.module].path;
        currentClass_ = p.name;
        depth_ = p.depth;
        for (StaticField &field : p.decl->staticFields)
            visitExpr(field.init);
        for (FuncDecl &ctor : p.decl->constructors)
            visitBlock(ctor.body);
        for (FuncDecl &method : p.decl->methods)
            visitBlock(method.body);
        depth_ = 0;
        bound_ = savedBound;
        file_ = savedFile;
        currentClass_ = savedClass;
    }

    // Each instance is declared right after its generic class, so its static fields start before the code that uses it.
    void placeInstances()
    {
        for (size_t m = 0; m < project_.modules.size(); ++m)
        {
            std::unordered_map<const Stmt *, StmtPtr> moved;
            std::vector<StmtPtr> &items = project_.modules[m].program.items;
            for (const Placement &p : placements_)
                if (p.module == m)
                    moved[p.instance] = nullptr;
            if (moved.empty())
                continue;
            std::vector<StmtPtr> ordered;
            for (StmtPtr &item : items)
            {
                if (auto it = moved.find(item.get()); it != moved.end())
                    it->second = std::move(item);
                else
                    ordered.push_back(std::move(item));
            }
            items.clear();
            for (StmtPtr &item : ordered)
            {
                const Stmt *self = item.get();
                items.push_back(std::move(item));
                for (const Placement &p : placements_)
                    if (p.module == m && p.generic == self)
                        items.push_back(std::move(moved.at(p.instance)));
            }
        }
    }

    // The class named `owner` as seen from the class being visited: its instance when `owner` is generic.
    std::string reach(const std::string &owner) const
    {
        if (!genericClasses_.count(owner))
            return owner;
        for (std::string name = currentClass_; !name.empty(); name = decls_.at(name)->base)
        {
            auto origin = origins_.find(name);
            if (name == owner || (origin != origins_.end() && origin->second == owner))
                return name;
        }
        return owner;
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
        rewrite(t);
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
                {
                    visitExpr(n.base);
                    if (!n.staticSymbol.empty())
                    {
                        size_t dot = n.staticSymbol.size() - n.name.size() - 1;
                        n.staticSymbol = reach(n.staticSymbol.substr(0, dot)) + "." + n.name;
                    }
                }
                else if constexpr (std::is_same_v<N, ClassLit>)
                {
                    for (FieldInit &f : n.fields)
                        visitExpr(f.value);
                    if (!n.typeArgs.empty())
                        n.name = e.type.name;
                    n.typeArgs.clear();
                }
                else if constexpr (std::is_same_v<N, SuperCall>)
                    visitExprs(n.args);
                else if constexpr (std::is_same_v<N, New>)
                {
                    visitExprs(n.args);
                    if (!n.typeArgs.empty())
                        n.name = e.type.name;
                    n.typeArgs.clear();
                }
                else if constexpr (std::is_same_v<N, Call>)
                {
                    visitExpr(n.target);
                    visitExprs(n.args);
                    if (n.isSuper)
                        n.symbol = reach(n.symbol);
                    else if (!n.method && n.symbol.size() > n.callee.size() + 1 &&
                             n.symbol.compare(n.symbol.size() - n.callee.size() - 1, std::string::npos, "." + n.callee) == 0)
                        n.symbol = reach(n.symbol.substr(0, n.symbol.size() - n.callee.size() - 1)) + "." + n.callee;
                    for (Type &t : n.typeArgs)
                        visitType(t);
                    if (!n.typeArgs.empty())
                        instantiate(n, e);
                }
                else if constexpr (std::is_same_v<N, Lambda>)
                {
                    for (Param &p : n.params)
                        visitType(p.type);
                    visitExpr(n.value);
                    visitBlock(n.body);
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
            std::string savedClass = currentClass_;
            currentClass_.clear();
            ++depth_;
            visitFunc(made);
            --depth_;
            currentClass_ = savedClass;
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
