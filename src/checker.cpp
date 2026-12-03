#include "garud/checker.hpp"

#include <algorithm>
#include <functional>
#include <unordered_map>
#include <unordered_set>

#include "garud/builtins.hpp"
#include "garud/suggest.hpp"

namespace garud {

namespace {

enum class VarKind { Let, Param, Loop };

struct VarInfo {
    int slot = -1;
    TypePtr type;
    bool isMut = false;
    Span span;
    VarKind kind = VarKind::Let;
};

std::string q(const std::string& s) { return "`" + s + "`"; }
std::string q(const TypePtr& t) { return "`" + t->toString() + "`"; }

class Checker {
public:
    void run(Program& prog);

private:
    // ---- declarations
    void checkReserved(const std::string& name, Span span, const char* what);
    void validateType(const TypePtr& t, Span span);
    void checkStructCycles(Program& prog);
    void checkFn(FnDecl& fn);

    // ---- scopes
    void pushScope() { scopes_.emplace_back(); }
    void popScope() { scopes_.pop_back(); }
    VarInfo* lookup(const std::string& name);
    int declare(const std::string& name, Span span, TypePtr type, bool isMut, VarKind kind);
    std::vector<std::string> visibleNames() const;

    // ---- statements
    void checkBlock(Block& b);
    void checkStmts(Block& b);
    void checkStmt(Stmt& s);
    void checkLet(LetStmt& s);
    void checkAssign(AssignStmt& s);
    void checkIf(IfStmt& s);
    void checkFor(ForStmt& s);
    void checkReturn(ReturnStmt& s);
    void checkCondition(Expr& cond);

    // ---- expressions
    TypePtr checkExpr(Expr& e, const TypePtr& hint = nullptr);
    TypePtr checkValue(Expr& e, const TypePtr& hint = nullptr);
    TypePtr checkArray(ArrayLit& e, const TypePtr& hint);
    TypePtr checkUnary(UnaryExpr& e);
    TypePtr checkBinary(BinaryExpr& e);
    TypePtr checkCall(CallExpr& e);
    TypePtr checkBuiltin(CallExpr& e, Builtin b);
    TypePtr checkIndex(IndexExpr& e);
    TypePtr checkField(FieldExpr& e);
    TypePtr checkStructLit(StructLitExpr& e);
    TypePtr checkCast(CastExpr& e);

    void expectType(Expr& e, const TypePtr& expected, const char* code = "E0301");
    void expectArgCount(CallExpr& e, size_t min, size_t max, const FnDecl* decl = nullptr);
    void requireMutable(Expr& target, const std::string& action);
    [[noreturn]] void binaryError(const Span& op, const std::string& opText, Expr& lhs, Expr& rhs, bool assign);

    // ---- flow analysis
    static bool blockReturns(const Block& b);
    static bool stmtReturns(const Stmt& s);
    static bool containsBreak(const Block& b);

    std::unordered_map<std::string, const StructDecl*> structs_;
    std::unordered_map<std::string, const FnDecl*> fns_;
    std::vector<std::unordered_map<std::string, VarInfo>> scopes_;
    FnDecl* fn_ = nullptr;
    int slots_ = 0;
    int loops_ = 0;
};

// ------------------------------------------------------------ declarations ---

void Checker::checkReserved(const std::string& name, Span span, const char* what) {
    if (isBuiltinTypeName(name))
        Diagnostic(Phase::Check, "E0207", span, q(name) + " is a reserved name")
            .label(std::string("cannot be used as ") + what)
            .note("`" + name + "` is a built-in type")
            .help("choose a different name")
            .raise();
    if (findBuiltin(name))
        Diagnostic(Phase::Check, "E0207", span, q(name) + " is a reserved name")
            .label(std::string("cannot be used as ") + what)
            .note("`" + name + "` is a built-in function")
            .help("choose a different name")
            .raise();
}

void Checker::validateType(const TypePtr& t, Span span) {
    switch (t->kind) {
        case TypeKind::Array: validateType(t->elem, span); return;
        case TypeKind::Struct: {
            if (structs_.count(t->name)) return;
            std::vector<std::string> names = {"int", "float", "bool", "string"};
            for (const auto& [n, d] : structs_) names.push_back(n);
            Diagnostic d(Phase::Check, "E0203", span, "unknown type " + q(t->name));
            d.label("not a built-in type or a declared struct");
            if (auto m = closestMatch(t->name, names)) d.help("a type with a similar name exists: " + q(*m));
            d.raise();
        }
        default: return;
    }
}

void Checker::checkStructCycles(Program& prog) {
    std::unordered_map<std::string, int> state;
    std::vector<const StructDecl*> path;
    std::function<void(const StructDecl*)> visit = [&](const StructDecl* d) {
        state[d->name] = 1;
        path.push_back(d);
        for (const auto& f : d->fields) {
            if (f.type->kind != TypeKind::Struct) continue;  // arrays break the cycle
            const StructDecl* target = structs_.at(f.type->name);
            const int st = state[target->name];
            if (st == 1) {
                size_t start = 0;
                while (path[start] != target) ++start;
                std::string chain;
                for (size_t i = start; i < path.size(); ++i) chain += q(path[i]->name) + " contains ";
                chain += q(target->name);
                Diagnostic(Phase::Check, "E0210", f.typeSpan, "struct " + q(target->name) + " contains itself")
                    .label("this field makes the size of the struct infinite")
                    .note(chain)
                    .help("wrap the field in an array, for example `[" + f.type->name + "]`")
                    .raise();
            }
            if (st == 0) visit(target);
        }
        path.pop_back();
        state[d->name] = 2;
    };
    for (auto& s : prog.structs)
        if (state[s->name] == 0) visit(s.get());
}

void Checker::run(Program& prog) {
    // 1. names of structs and functions
    for (auto& s : prog.structs) {
        checkReserved(s->name, s->span, "a struct name");
        auto it = structs_.find(s->name);
        if (it != structs_.end())
            Diagnostic(Phase::Check, "E0204", s->span, "struct " + q(s->name) + " is defined twice")
                .label("second definition")
                .secondary(it->second->span, "first definition")
                .raise();
        structs_[s->name] = s.get();
    }
    for (auto& f : prog.fns) {
        checkReserved(f->name, f->span, "a function name");
        if (auto it = structs_.find(f->name); it != structs_.end())
            Diagnostic(Phase::Check, "E0204", f->span, "function " + q(f->name) + " has the same name as a struct")
                .label("function defined here")
                .secondary(it->second->span, "struct defined here")
                .raise();
        if (auto it = fns_.find(f->name); it != fns_.end())
            Diagnostic(Phase::Check, "E0204", f->span, "function " + q(f->name) + " is defined twice")
                .label("second definition")
                .secondary(it->second->span, "first definition")
                .raise();
        fns_[f->name] = f.get();
    }

    // 2. struct fields
    for (auto& s : prog.structs) {
        std::unordered_map<std::string, Span> seen;
        for (auto& f : s->fields) {
            if (auto it = seen.find(f.name); it != seen.end())
                Diagnostic(Phase::Check, "E0206", f.span, "field " + q(f.name) + " is declared twice in " + q(s->name))
                    .label("duplicate field")
                    .secondary(it->second, "first declared here")
                    .raise();
            seen[f.name] = f.span;
            validateType(f.type, f.typeSpan);
        }
    }
    checkStructCycles(prog);

    // 3. signatures
    for (auto& f : prog.fns) {
        std::unordered_map<std::string, Span> seen;
        for (auto& p : f->params) {
            if (auto it = seen.find(p.name); it != seen.end())
                Diagnostic(Phase::Check, "E0206", p.span, "parameter " + q(p.name) + " is declared twice")
                    .label("duplicate parameter")
                    .secondary(it->second, "first declared here")
                    .raise();
            seen[p.name] = p.span;
            checkReserved(p.name, p.span, "a parameter name");
            validateType(p.type, p.typeSpan);
        }
        if (f->ret) validateType(f->ret, f->retSpan);
    }

    // 4. main
    auto mainIt = fns_.find("main");
    if (mainIt == fns_.end())
        Diagnostic(Phase::Check, "E0208", Span{1, 1, 1}, "the program has no `main` function")
            .label("execution starts at `task main()`")
            .help("add `task main() { ... }`")
            .raise();
    const FnDecl* mainFn = mainIt->second;
    if (!mainFn->params.empty())
        Diagnostic(Phase::Check, "E0208", mainFn->params[0].span, "`main` cannot take parameters")
            .label("remove the parameters")
            .raise();
    if (mainFn->ret)
        Diagnostic(Phase::Check, "E0208", mainFn->retSpan, "`main` cannot return a value")
            .label("remove the return type")
            .raise();
    prog.mainFn = mainFn;

    // 5. bodies
    for (auto& f : prog.fns) checkFn(*f);
}

void Checker::checkFn(FnDecl& fn) {
    fn_ = &fn;
    slots_ = 0;
    loops_ = 0;
    scopes_.clear();
    pushScope();
    for (auto& p : fn.params) declare(p.name, p.span, p.type, p.isMut, VarKind::Param);
    checkStmts(fn.body);
    popScope();
    if (fn.ret && !blockReturns(fn.body))
        Diagnostic(Phase::Check, "E0403", fn.span, "function " + q(fn.name) + " may reach its end without returning a value")
            .label("not every path returns")
            .secondary(fn.retSpan, "declared to return " + q(fn.ret))
            .help("add a final `yield`, or an `otherwise` branch that yields")
            .raise();
    fn.slotCount = slots_;
    fn_ = nullptr;
}

// ------------------------------------------------------------------ scopes ---

VarInfo* Checker::lookup(const std::string& name) {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto f = it->find(name);
        if (f != it->end()) return &f->second;
    }
    return nullptr;
}

std::vector<std::string> Checker::visibleNames() const {
    std::vector<std::string> out;
    for (const auto& s : scopes_)
        for (const auto& [n, v] : s) out.push_back(n);
    return out;
}

int Checker::declare(const std::string& name, Span span, TypePtr type, bool isMut, VarKind kind) {
    checkReserved(name, span, "a variable name");
    if (VarInfo* prev = lookup(name))
        Diagnostic(Phase::Check, "E0205", span, "variable " + q(name) + " is already declared")
            .label("declared again here")
            .secondary(prev->span, "first declared here")
            .note("Garud does not allow shadowing")
            .help("choose a different name, or declare the first one with `var` and assign to it")
            .raise();
    VarInfo v;
    v.slot = slots_++;
    v.type = std::move(type);
    v.isMut = isMut;
    v.span = span;
    v.kind = kind;
    scopes_.back()[name] = v;
    return v.slot;
}

// -------------------------------------------------------------- statements ---

void Checker::checkBlock(Block& b) {
    pushScope();
    checkStmts(b);
    popScope();
}

void Checker::checkStmts(Block& b) {
    for (auto& s : b) checkStmt(*s);
}

void Checker::checkStmt(Stmt& s) {
    switch (s.kind) {
        case StmtKind::Let: checkLet(as<LetStmt>(s)); break;
        case StmtKind::Assign: checkAssign(as<AssignStmt>(s)); break;
        case StmtKind::Expr: checkExpr(*as<ExprStmt>(s).expr); break;
        case StmtKind::If: checkIf(as<IfStmt>(s)); break;
        case StmtKind::While: {
            auto& w = as<WhileStmt>(s);
            checkCondition(*w.cond);
            ++loops_;
            checkBlock(w.body);
            --loops_;
            break;
        }
        case StmtKind::Loop: {
            ++loops_;
            checkBlock(as<LoopStmt>(s).body);
            --loops_;
            break;
        }
        case StmtKind::For: checkFor(as<ForStmt>(s)); break;
        case StmtKind::Break:
        case StmtKind::Continue:
            if (loops_ == 0) {
                const char* kw = s.kind == StmtKind::Break ? "stop" : "skip";
                Diagnostic(Phase::Check, "E0402", s.span, std::string("`") + kw + "` outside of a loop")
                    .label("not inside `during`, `repeat` or `each`")
                    .raise();
            }
            break;
        case StmtKind::Return: checkReturn(as<ReturnStmt>(s)); break;
    }
}

void Checker::checkLet(LetStmt& s) {
    TypePtr type;
    if (s.declared) {
        validateType(s.declared, s.typeSpan);
        checkValue(*s.init, s.declared);
        expectType(*s.init, s.declared);
        type = s.declared;
    } else {
        type = checkValue(*s.init);
    }
    s.slot = declare(s.name, s.span, type, s.isMut, VarKind::Let);
}

void Checker::checkCondition(Expr& cond) {
    TypePtr t = checkValue(cond);
    if (t->kind != TypeKind::Bool) {
        Diagnostic d(Phase::Check, "E0308", cond.full, "condition must be `bool`, found " + q(t));
        d.label("expected `bool`");
        if (t->kind == TypeKind::Int) d.help("compare explicitly, for example `x != 0`");
        d.raise();
    }
}

void Checker::checkIf(IfStmt& s) {
    for (auto& br : s.branches) {
        checkCondition(*br.cond);
        checkBlock(br.body);
    }
    if (s.elseBody) checkBlock(*s.elseBody);
}

void Checker::checkFor(ForStmt& s) {
    TypePtr varType;
    TypePtr from = checkValue(*s.from);
    if (s.to) {
        expectType(*s.from, Type::intT());
        checkValue(*s.to);
        expectType(*s.to, Type::intT());
        varType = Type::intT();
    } else {
        if (from->kind != TypeKind::Array)
            Diagnostic(Phase::Check, "E0301", s.from->full, "mismatched types")
                .label("expected an array or a range, found " + q(from))
                .help("loop over an array, or over a range such as `0 to n`")
                .raise();
        varType = from->elem;
    }
    pushScope();
    s.slot = declare(s.var, s.span, varType, false, VarKind::Loop);
    ++loops_;
    checkStmts(s.body);
    --loops_;
    popScope();
}

void Checker::checkReturn(ReturnStmt& s) {
    if (!fn_->ret) {
        if (s.value) {
            checkExpr(*s.value);
            Diagnostic(Phase::Check, "E0310", s.value->full, "function " + q(fn_->name) + " returns nothing")
                .label("a value is returned here")
                .secondary(fn_->span, "declared without a return type")
                .help("add `gives " + (s.value->type ? s.value->type->toString() : std::string("<type>")) +
                      "` to the function, or remove the value")
                .raise();
        }
        return;
    }
    if (!s.value)
        Diagnostic(Phase::Check, "E0310", s.span, "`yield` needs a value")
            .label("expected a value of type " + q(fn_->ret))
            .secondary(fn_->retSpan, "return type declared here")
            .raise();
    checkValue(*s.value, fn_->ret);
    expectType(*s.value, fn_->ret, "E0310");
}

void Checker::checkAssign(AssignStmt& s) {
    TypePtr target = checkValue(*s.target);
    requireMutable(*s.target, "assign to");
    checkValue(*s.value, target);
    if (s.op == AssignOp::Set) {
        expectType(*s.value, target);
        return;
    }
    const TypePtr& vt = s.value->type;
    const bool same = sameType(target, vt);
    bool ok = false;
    if (same) {
        switch (s.op) {
            case AssignOp::Add: ok = target->isNumeric() || target->kind == TypeKind::String; break;
            case AssignOp::Sub:
            case AssignOp::Mul:
            case AssignOp::Div: ok = target->isNumeric(); break;
            case AssignOp::Rem: ok = target->kind == TypeKind::Int; break;
            default: break;
        }
    }
    if (!ok) binaryError(s.span, toString(s.op), *s.target, *s.value, true);
}

// ------------------------------------------------------------- expressions ---

void Checker::expectType(Expr& e, const TypePtr& expected, const char* code) {
    if (sameType(e.type, expected)) return;
    Diagnostic d(Phase::Check, code, e.full,
                 std::string(code) == "E0310" ? "returned value has the wrong type" : "mismatched types");
    d.label("expected " + q(expected) + ", found " + q(e.type));
    const auto k1 = expected->kind, k2 = e.type->kind;
    if (k1 == TypeKind::Float && k2 == TypeKind::Int) d.help("convert explicitly: `... as float`");
    else if (k1 == TypeKind::Int && k2 == TypeKind::Float) d.help("convert explicitly: `... as int` (truncates toward zero)");
    else if (k1 == TypeKind::String && (k2 == TypeKind::Int || k2 == TypeKind::Float || k2 == TypeKind::Bool))
        d.help("convert explicitly: `... as string`");
    else if (k1 == TypeKind::Int && k2 == TypeKind::Bool) d.help("convert explicitly: `... as int`");
    d.raise();
}

TypePtr Checker::checkValue(Expr& e, const TypePtr& hint) {
    TypePtr t = checkExpr(e, hint);
    if (t->kind == TypeKind::Void) {
        std::string who = "this call";
        if (e.kind == ExprKind::Call) who = q(as<CallExpr>(e).callee);
        Diagnostic(Phase::Check, "E0306", e.full, "a value is needed, but " + who + " returns nothing")
            .label("this call has no value")
            .help("use the call as a statement, or give the function a return type")
            .raise();
    }
    return t;
}

TypePtr Checker::checkExpr(Expr& e, const TypePtr& hint) {
    TypePtr t;
    switch (e.kind) {
        case ExprKind::Int: t = Type::intT(); break;
        case ExprKind::Float: t = Type::floatT(); break;
        case ExprKind::String: t = Type::stringT(); break;
        case ExprKind::Bool: t = Type::boolT(); break;
        case ExprKind::Array: t = checkArray(as<ArrayLit>(e), hint); break;
        case ExprKind::Var: {
            auto& v = as<VarExpr>(e);
            VarInfo* info = lookup(v.name);
            if (!info) {
                Diagnostic d(Phase::Check, "E0201", e.span, "cannot find variable " + q(v.name) + " in this scope");
                d.label("not found");
                if (auto m = closestMatch(v.name, visibleNames())) d.help("a variable with a similar name exists: " + q(*m));
                else if (fns_.count(v.name) || findBuiltin(v.name))
                    d.help(q(v.name) + " is a function; call it with `" + v.name + "(...)`");
                d.raise();
            }
            v.slot = info->slot;
            t = info->type;
            break;
        }
        case ExprKind::Unary: t = checkUnary(as<UnaryExpr>(e)); break;
        case ExprKind::Binary: t = checkBinary(as<BinaryExpr>(e)); break;
        case ExprKind::Call: t = checkCall(as<CallExpr>(e)); break;
        case ExprKind::Index: t = checkIndex(as<IndexExpr>(e)); break;
        case ExprKind::Field: t = checkField(as<FieldExpr>(e)); break;
        case ExprKind::StructLit: t = checkStructLit(as<StructLitExpr>(e)); break;
        case ExprKind::Cast: t = checkCast(as<CastExpr>(e)); break;
    }
    e.type = t;
    return t;
}

TypePtr Checker::checkArray(ArrayLit& e, const TypePtr& hint) {
    if (e.elements.empty()) {
        if (hint && hint->kind == TypeKind::Array) return hint;
        if (hint)
            Diagnostic(Phase::Check, "E0301", e.full, "mismatched types")
                .label("expected " + q(hint) + ", found an array")
                .raise();
        Diagnostic(Phase::Check, "E0305", e.full, "type annotations needed")
            .label("cannot tell what this empty array holds")
            .help("add a type annotation, for example `var xs: [int] = []`")
            .raise();
    }
    TypePtr elemHint = hint && hint->kind == TypeKind::Array ? hint->elem : nullptr;
    TypePtr elemType = checkValue(*e.elements[0], elemHint);
    for (size_t i = 1; i < e.elements.size(); ++i) {
        checkValue(*e.elements[i], elemType);
        if (!sameType(e.elements[i]->type, elemType))
            Diagnostic(Phase::Check, "E0301", e.elements[i]->full, "mismatched types in array literal")
                .label("expected " + q(elemType) + ", found " + q(e.elements[i]->type))
                .secondary(e.elements[0]->full, "the first item is " + q(elemType))
                .note("all items of an array must have the same type")
                .raise();
    }
    return Type::array(elemType);
}

TypePtr Checker::checkUnary(UnaryExpr& e) {
    TypePtr t = checkValue(*e.operand);
    const bool ok = e.op == UnaryOp::Neg ? t->isNumeric() : t->kind == TypeKind::Bool;
    if (!ok)
        Diagnostic(Phase::Check, "E0302", e.span,
                   std::string("cannot apply unary operator `") + toString(e.op) + "` to " + q(t))
            .label(e.op == UnaryOp::Neg ? "`-` needs an `int` or a `float`" : "`not` needs a `bool`")
            .secondary(e.operand->full, "this is " + q(t))
            .raise();
    return t;
}

void Checker::binaryError(const Span& op, const std::string& opText, Expr& lhs, Expr& rhs, bool assign) {
    const TypePtr& l = lhs.type;
    const TypePtr& r = rhs.type;
    const std::string what = assign ? "cannot apply `" + opText + "` to " + q(l) + " and " + q(r)
                                    : "cannot apply `" + opText + "` to " + q(l) + " and " + q(r);
    Diagnostic d(Phase::Check, "E0302", op, what);
    if (!sameType(l, r)) {
        d.label("no implementation for " + q(l) + " " + opText + " " + q(r));
        d.secondary(lhs.full, q(l)).secondary(rhs.full, q(r));
        if (l->isNumeric() && r->isNumeric()) d.help("operands must have the same type; convert one with `as`, e.g. `x as float`");
        else if (l->kind == TypeKind::String) d.help("to join text and a number, convert it first: `n as string`");
        d.note("Garud never converts between types implicitly");
    } else {
        d.label(q(opText) + " cannot be used with " + q(l));
        d.secondary(lhs.full, q(l));
        if (opText == "%" || opText == "%=") d.note("`%` only works on `int`");
        else if (opText == "&&" || opText == "||") d.note("logical operators need `bool` operands");
    }
    d.raise();
}

TypePtr Checker::checkBinary(BinaryExpr& e) {
    TypePtr l = checkValue(*e.lhs);
    TypePtr r = checkValue(*e.rhs, l);
    const bool same = sameType(l, r);
    const char* op = toString(e.op);
    switch (e.op) {
        case BinaryOp::And:
        case BinaryOp::Or:
            if (l->kind != TypeKind::Bool || r->kind != TypeKind::Bool) binaryError(e.span, op, *e.lhs, *e.rhs, false);
            return Type::boolT();
        case BinaryOp::Add:
            if (!same || !(l->isNumeric() || l->kind == TypeKind::String)) binaryError(e.span, op, *e.lhs, *e.rhs, false);
            return l;
        case BinaryOp::Sub:
        case BinaryOp::Mul:
        case BinaryOp::Div:
            if (!same || !l->isNumeric()) binaryError(e.span, op, *e.lhs, *e.rhs, false);
            return l;
        case BinaryOp::Rem:
            if (!same || l->kind != TypeKind::Int) binaryError(e.span, op, *e.lhs, *e.rhs, false);
            return l;
        case BinaryOp::Eq:
        case BinaryOp::Ne:
            if (!same) binaryError(e.span, op, *e.lhs, *e.rhs, false);
            return Type::boolT();
        case BinaryOp::Lt:
        case BinaryOp::Le:
        case BinaryOp::Gt:
        case BinaryOp::Ge:
            if (!same || !(l->isNumeric() || l->kind == TypeKind::String)) binaryError(e.span, op, *e.lhs, *e.rhs, false);
            return Type::boolT();
    }
    return Type::boolT();
}

void Checker::expectArgCount(CallExpr& e, size_t min, size_t max, const FnDecl* decl) {
    const size_t n = e.args.size();
    if (n >= min && n <= max) return;
    auto plural = [](size_t k) { return std::to_string(k) + (k == 1 ? " argument" : " arguments"); };
    const std::string expected = min == max ? plural(min) : std::to_string(min) + " or " + plural(max);
    Diagnostic d(Phase::Check, "E0303", n > max ? e.args[max]->full : e.full,
                 q(e.callee) + " takes " + expected + ", but " + std::to_string(n) + (n == 1 ? " was" : " were") + " supplied");
    d.label(n > max ? "unexpected argument" : "expected " + expected + ", found " + std::to_string(n));
    if (decl) d.secondary(decl->span, "function declared here");
    d.raise();
}

TypePtr Checker::checkCall(CallExpr& e) {
    auto it = fns_.find(e.callee);
    if (it != fns_.end()) {
        const FnDecl* fn = it->second;
        e.fn = fn;
        expectArgCount(e, fn->params.size(), fn->params.size(), fn);
        for (size_t i = 0; i < e.args.size(); ++i) {
            checkValue(*e.args[i], fn->params[i].type);
            if (!sameType(e.args[i]->type, fn->params[i].type))
                Diagnostic(Phase::Check, "E0301", e.args[i]->full, "mismatched types in call to " + q(fn->name))
                    .label("expected " + q(fn->params[i].type) + ", found " + q(e.args[i]->type))
                    .secondary(fn->params[i].typeSpan, "parameter " + q(fn->params[i].name) + " declared here")
                    .raise();
        }
        return fn->ret ? fn->ret : Type::voidT();
    }
    if (auto b = findBuiltin(e.callee)) {
        e.builtin = b;
        return checkBuiltin(e, *b);
    }
    if (VarInfo* v = lookup(e.callee))
        Diagnostic(Phase::Check, "E0119", e.span, q(e.callee) + " is a variable, not a function")
            .label("cannot call a variable")
            .secondary(v->span, "declared here")
            .note("Garud has no function values")
            .raise();
    std::vector<std::string> names = builtinNames();
    for (const auto& [n, f] : fns_) names.push_back(n);
    Diagnostic d(Phase::Check, "E0202", e.span, "cannot find function " + q(e.callee));
    d.label("not found");
    if (auto m = closestMatch(e.callee, names)) d.help("a function with a similar name exists: " + q(*m));
    d.raise();
}

TypePtr Checker::checkBuiltin(CallExpr& e, Builtin b) {
    auto arrayArg = [&](size_t i) -> TypePtr {
        TypePtr t = checkValue(*e.args[i]);
        if (t->kind != TypeKind::Array)
            Diagnostic(Phase::Check, "E0301", e.args[i]->full, "mismatched types in call to " + q(e.callee))
                .label("expected an array, found " + q(t))
                .raise();
        return t;
    };
    switch (b) {
        case Builtin::Show:
            expectArgCount(e, 1, 1);
            checkValue(*e.args[0]);
            return Type::voidT();
        case Builtin::Write:
            expectArgCount(e, 0, 1);
            if (!e.args.empty()) checkValue(*e.args[0]);
            return Type::voidT();
        case Builtin::Size: {
            expectArgCount(e, 1, 1);
            TypePtr t = checkValue(*e.args[0]);
            if (t->kind != TypeKind::Array && t->kind != TypeKind::String)
                Diagnostic(Phase::Check, "E0301", e.args[0]->full, "mismatched types in call to `size`")
                    .label("expected an array or a string, found " + q(t))
                    .raise();
            return Type::intT();
        }
        case Builtin::Append: {
            expectArgCount(e, 2, 2);
            TypePtr arr = arrayArg(0);
            requireMutable(*e.args[0], "append to");
            checkValue(*e.args[1], arr->elem);
            if (!sameType(e.args[1]->type, arr->elem))
                Diagnostic(Phase::Check, "E0301", e.args[1]->full, "mismatched types in call to `append`")
                    .label("expected " + q(arr->elem) + ", found " + q(e.args[1]->type))
                    .secondary(e.args[0]->full, "this array holds " + q(arr->elem))
                    .raise();
            return Type::voidT();
        }
        case Builtin::Take: {
            expectArgCount(e, 1, 1);
            TypePtr arr = arrayArg(0);
            requireMutable(*e.args[0], "take from");
            return arr->elem;
        }
        case Builtin::Read:
            expectArgCount(e, 0, 0);
            return Type::stringT();
        case Builtin::Root: {
            expectArgCount(e, 1, 1);
            checkValue(*e.args[0], Type::floatT());
            expectType(*e.args[0], Type::floatT());
            return Type::floatT();
        }
        case Builtin::Magnitude: {
            expectArgCount(e, 1, 1);
            TypePtr t = checkValue(*e.args[0]);
            if (!t->isNumeric())
                Diagnostic(Phase::Check, "E0301", e.args[0]->full, "mismatched types in call to `magnitude`")
                    .label("expected `int` or `float`, found " + q(t))
                    .raise();
            return t;
        }
    }
    return Type::voidT();
}

TypePtr Checker::checkIndex(IndexExpr& e) {
    TypePtr base = checkValue(*e.base);
    if (base->kind != TypeKind::Array && base->kind != TypeKind::String)
        Diagnostic(Phase::Check, "E0307", e.span, "cannot index into a value of type " + q(base))
            .label("only arrays and strings can be indexed")
            .secondary(e.base->full, "this is " + q(base))
            .raise();
    checkValue(*e.index, Type::intT());
    expectType(*e.index, Type::intT());
    return base->kind == TypeKind::Array ? base->elem : Type::stringT();
}

TypePtr Checker::checkField(FieldExpr& e) {
    TypePtr base = checkValue(*e.base);
    if (base->kind != TypeKind::Struct)
        Diagnostic(Phase::Check, "E0307", e.span, "cannot access field " + q(e.name) + " of a value of type " + q(base))
            .label("only structs have fields")
            .secondary(e.base->full, "this is " + q(base))
            .raise();
    const StructDecl* decl = structs_.at(base->name);
    const int idx = decl->indexOf(e.name);
    if (idx < 0) {
        std::vector<std::string> names;
        for (const auto& f : decl->fields) names.push_back(f.name);
        Diagnostic d(Phase::Check, "E0209", e.span, "struct " + q(decl->name) + " has no field " + q(e.name));
        d.label("unknown field");
        if (auto m = closestMatch(e.name, names)) d.help("a field with a similar name exists: " + q(*m));
        d.secondary(decl->span, "struct declared here");
        d.raise();
    }
    e.fieldIndex = idx;
    return decl->fields[idx].type;
}

TypePtr Checker::checkStructLit(StructLitExpr& e) {
    auto it = structs_.find(e.name);
    if (it == structs_.end()) validateType(Type::structT(e.name), e.span);  // raises E0203
    const StructDecl* decl = it->second;
    e.decl = decl;
    std::vector<int> given(decl->fields.size(), -1);
    std::vector<std::string> fieldNames;
    for (const auto& f : decl->fields) fieldNames.push_back(f.name);
    for (size_t i = 0; i < e.fields.size(); ++i) {
        FieldInit& init = e.fields[i];
        const int idx = decl->indexOf(init.name);
        if (idx < 0) {
            Diagnostic d(Phase::Check, "E0209", init.span, "struct " + q(decl->name) + " has no field " + q(init.name));
            d.label("unknown field");
            if (auto m = closestMatch(init.name, fieldNames)) d.help("a field with a similar name exists: " + q(*m));
            d.secondary(decl->span, "struct declared here");
            d.raise();
        }
        if (given[idx] >= 0)
            Diagnostic(Phase::Check, "E0309", init.span, "field " + q(init.name) + " is given twice")
                .label("duplicate initializer")
                .secondary(e.fields[given[idx]].span, "first given here")
                .raise();
        given[idx] = static_cast<int>(i);
        e.order.push_back(idx);
        checkValue(*init.value, decl->fields[idx].type);
        expectType(*init.value, decl->fields[idx].type);
    }
    std::string missing;
    for (size_t i = 0; i < given.size(); ++i)
        if (given[i] < 0) missing += (missing.empty() ? "" : ", ") + q(decl->fields[i].name);
    if (!missing.empty())
        Diagnostic(Phase::Check, "E0309", e.span, "missing fields in initializer of " + q(decl->name))
            .label("missing " + missing)
            .secondary(decl->span, "struct declared here")
            .raise();
    return Type::structT(decl->name);
}

TypePtr Checker::checkCast(CastExpr& e) {
    validateType(e.target, e.span);
    TypePtr from = checkValue(*e.operand);
    const TypeKind f = from->kind, t = e.target->kind;
    bool ok = false;
    if (t == TypeKind::Float) ok = f == TypeKind::Int || f == TypeKind::String;
    else if (t == TypeKind::Int) ok = f == TypeKind::Float || f == TypeKind::Bool || f == TypeKind::String;
    else if (t == TypeKind::String) ok = f == TypeKind::Int || f == TypeKind::Float || f == TypeKind::Bool;
    if (ok) return e.target;
    Diagnostic d(Phase::Check, "E0304", e.span, "cannot convert " + q(from) + " to " + q(e.target));
    d.label("invalid conversion");
    d.secondary(e.operand->full, "this is " + q(from));
    if (sameType(from, e.target)) d.note("the value already has this type");
    else if (t == TypeKind::Bool && f == TypeKind::Int) d.help("compare instead: `x != 0`");
    else if (t == TypeKind::Bool && f == TypeKind::String) d.help("compare instead: `s == \"true\"`");
    d.note("`as` supports: int -> float, float -> int, bool -> int, int/float/bool -> string, string -> int/float");
    d.raise();
}

// -------------------------------------------------------------- mutability ---

void Checker::requireMutable(Expr& target, const std::string& action) {
    Expr* cur = &target;
    for (;;) {
        switch (cur->kind) {
            case ExprKind::Var: {
                auto& v = as<VarExpr>(*cur);
                VarInfo* info = lookup(v.name);
                if (info->isMut) return;
                Diagnostic d(Phase::Check, "E0401", target.full,
                             "cannot " + action + " " + q(v.name) + ", as it is not declared as mutable");
                d.label("not mutable");
                d.secondary(info->span, "declared here without `var`");
                if (info->kind == VarKind::Param) d.help("declare the parameter as `var " + v.name + ": ...`");
                else if (info->kind == VarKind::Loop) d.help("loop variables cannot be changed; copy it into a `var` variable");
                else d.help("declare it with `var " + v.name + "`");
                d.raise();
            }
            case ExprKind::Index: {
                auto& ix = as<IndexExpr>(*cur);
                if (ix.base->type->kind == TypeKind::String)
                    Diagnostic(Phase::Check, "E0404", cur->full, "cannot modify a character of a string")
                        .label("strings are immutable")
                        .help("build a new string instead")
                        .raise();
                cur = ix.base.get();
                break;
            }
            case ExprKind::Field: cur = as<FieldExpr>(*cur).base.get(); break;
            default:
                Diagnostic(Phase::Check, "E0404", cur->full, "cannot modify a temporary value")
                    .label("this value is not stored in a variable")
                    .help("store it in a `var` variable first")
                    .raise();
        }
    }
}

// ----------------------------------------------------------- flow analysis ---

bool Checker::containsBreak(const Block& b) {
    for (const auto& s : b) {
        if (s->kind == StmtKind::Break) return true;
        if (s->kind == StmtKind::If) {
            const auto& i = as<IfStmt>(*s);
            for (const auto& br : i.branches)
                if (containsBreak(br.body)) return true;
            if (i.elseBody && containsBreak(*i.elseBody)) return true;
        }
        // breaks inside nested loops belong to those loops
    }
    return false;
}

bool Checker::stmtReturns(const Stmt& s) {
    switch (s.kind) {
        case StmtKind::Return: return true;
        case StmtKind::If: {
            const auto& i = as<IfStmt>(s);
            if (!i.elseBody) return false;
            for (const auto& br : i.branches)
                if (!blockReturns(br.body)) return false;
            return blockReturns(*i.elseBody);
        }
        case StmtKind::Loop: return !containsBreak(as<LoopStmt>(s).body);
        default: return false;
    }
}

bool Checker::blockReturns(const Block& b) {
    for (const auto& s : b)
        if (stmtReturns(*s)) return true;
    return false;
}

}  // namespace

void checkProgram(Program& program) {
    Checker c;
    c.run(program);
}

}  // namespace garud
