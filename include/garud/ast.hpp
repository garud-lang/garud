#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "garud/builtins.hpp"
#include "garud/error.hpp"
#include "garud/types.hpp"

namespace garud {

struct Expr;
struct Stmt;
struct FnDecl;
struct StructDecl;
using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using Block = std::vector<StmtPtr>;

// ------------------------------------------------------------ expressions ---

enum class ExprKind { Int, Float, String, Bool, Array, Var, Unary, Binary, Call, Index, Field, StructLit, Cast };
enum class UnaryOp { Neg, Not };
enum class BinaryOp { Add, Sub, Mul, Div, Rem, Eq, Ne, Lt, Le, Gt, Ge, And, Or };

struct Expr {
    ExprKind kind;
    Span span;     // the most telling token (operator, name, ...) - used for precise labels
    Span full;     // the whole expression, for underlining
    TypePtr type;  // filled in by the checker
    virtual ~Expr() = default;

protected:
    Expr(ExprKind k, Span s) : kind(k), span(s), full(s) {}
};

struct IntLit final : Expr {
    int64_t value;
    IntLit(Span s, int64_t v) : Expr(ExprKind::Int, s), value(v) {}
};

struct FloatLit final : Expr {
    double value;
    FloatLit(Span s, double v) : Expr(ExprKind::Float, s), value(v) {}
};

struct StringLit final : Expr {
    std::string value;
    StringLit(Span s, std::string v) : Expr(ExprKind::String, s), value(std::move(v)) {}
};

struct BoolLit final : Expr {
    bool value;
    BoolLit(Span s, bool v) : Expr(ExprKind::Bool, s), value(v) {}
};

struct ArrayLit final : Expr {
    std::vector<ExprPtr> elements;
    ArrayLit(Span s, std::vector<ExprPtr> e) : Expr(ExprKind::Array, s), elements(std::move(e)) {}
};

struct VarExpr final : Expr {
    std::string name;
    int slot = -1;  // frame slot, set by the checker
    VarExpr(Span s, std::string n) : Expr(ExprKind::Var, s), name(std::move(n)) {}
};

struct UnaryExpr final : Expr {
    UnaryOp op;
    ExprPtr operand;
    UnaryExpr(Span s, UnaryOp o, ExprPtr e) : Expr(ExprKind::Unary, s), op(o), operand(std::move(e)) {}
};

struct BinaryExpr final : Expr {
    BinaryOp op;
    ExprPtr lhs, rhs;
    BinaryExpr(Span s, BinaryOp o, ExprPtr l, ExprPtr r)
        : Expr(ExprKind::Binary, s), op(o), lhs(std::move(l)), rhs(std::move(r)) {}
};

struct CallExpr final : Expr {
    std::string callee;
    std::vector<ExprPtr> args;
    const FnDecl* fn = nullptr;       // set by the checker for user functions
    std::optional<Builtin> builtin;   // set by the checker for built-ins
    CallExpr(Span s, std::string c, std::vector<ExprPtr> a)
        : Expr(ExprKind::Call, s), callee(std::move(c)), args(std::move(a)) {}
};

struct IndexExpr final : Expr {
    ExprPtr base, index;
    IndexExpr(Span s, ExprPtr b, ExprPtr i) : Expr(ExprKind::Index, s), base(std::move(b)), index(std::move(i)) {}
};

struct FieldExpr final : Expr {
    ExprPtr base;
    std::string name;
    int fieldIndex = -1;  // set by the checker
    FieldExpr(Span s, ExprPtr b, std::string n) : Expr(ExprKind::Field, s), base(std::move(b)), name(std::move(n)) {}
};

struct FieldInit {
    std::string name;
    ExprPtr value;
    Span span;
};

struct StructLitExpr final : Expr {
    std::string name;
    std::vector<FieldInit> fields;
    const StructDecl* decl = nullptr;  // set by the checker
    std::vector<int> order;            // declared-field index of each initializer, set by the checker
    StructLitExpr(Span s, std::string n) : Expr(ExprKind::StructLit, s), name(std::move(n)) {}
};

struct CastExpr final : Expr {
    ExprPtr operand;
    TypePtr target;
    CastExpr(Span s, ExprPtr e, TypePtr t) : Expr(ExprKind::Cast, s), operand(std::move(e)), target(std::move(t)) {}
};

// ------------------------------------------------------------- statements ---

enum class StmtKind { Let, Assign, Expr, If, While, Loop, For, Break, Continue, Return };
enum class AssignOp { Set, Add, Sub, Mul, Div, Rem };

struct Stmt {
    StmtKind kind;
    Span span;
    virtual ~Stmt() = default;

protected:
    Stmt(StmtKind k, Span s) : kind(k), span(s) {}
};

struct LetStmt final : Stmt {
    std::string name;
    bool isMut = false;
    TypePtr declared;  // optional annotation
    Span typeSpan;     // where the annotation is written
    ExprPtr init;
    int slot = -1;     // set by the checker
    explicit LetStmt(Span s) : Stmt(StmtKind::Let, s) {}
};

struct AssignStmt final : Stmt {
    AssignOp op = AssignOp::Set;
    ExprPtr target, value;
    explicit AssignStmt(Span s) : Stmt(StmtKind::Assign, s) {}
};

struct ExprStmt final : Stmt {
    ExprPtr expr;
    ExprStmt(Span s, ExprPtr e) : Stmt(StmtKind::Expr, s), expr(std::move(e)) {}
};

struct IfBranch {
    ExprPtr cond;
    Block body;
};

struct IfStmt final : Stmt {
    std::vector<IfBranch> branches;  // `when` followed by any `otherwise when`s
    std::optional<Block> elseBody;
    explicit IfStmt(Span s) : Stmt(StmtKind::If, s) {}
};

struct WhileStmt final : Stmt {
    ExprPtr cond;
    Block body;
    explicit WhileStmt(Span s) : Stmt(StmtKind::While, s) {}
};

struct LoopStmt final : Stmt {
    Block body;
    explicit LoopStmt(Span s) : Stmt(StmtKind::Loop, s) {}
};

// `for i in a..b` (to != null) or `for x in array` (to == null, from is the array).
struct ForStmt final : Stmt {
    std::string var;
    ExprPtr from, to;
    bool inclusive = false;
    Block body;
    int slot = -1;  // set by the checker
    explicit ForStmt(Span s) : Stmt(StmtKind::For, s) {}
};

struct BreakStmt final : Stmt {
    explicit BreakStmt(Span s) : Stmt(StmtKind::Break, s) {}
};

struct ContinueStmt final : Stmt {
    explicit ContinueStmt(Span s) : Stmt(StmtKind::Continue, s) {}
};

struct ReturnStmt final : Stmt {
    ExprPtr value;  // may be null
    explicit ReturnStmt(Span s) : Stmt(StmtKind::Return, s) {}
};

// ----------------------------------------------------------- declarations ---

struct Param {
    std::string name;
    TypePtr type;
    bool isMut = false;
    Span span;
    Span typeSpan;
};

struct FnDecl {
    std::string name;
    std::vector<Param> params;
    TypePtr ret;
    Span retSpan;  // the return type, or the function name if there is none
    Block body;
    Span span;
    int slotCount = 0;  // number of local slots a call needs, set by the checker
};

struct FieldDecl {
    std::string name;
    TypePtr type;
    Span span;
    Span typeSpan;
};

struct StructDecl {
    std::string name;
    std::vector<FieldDecl> fields;
    Span span;

    int indexOf(const std::string& field) const {
        for (size_t i = 0; i < fields.size(); ++i)
            if (fields[i].name == field) return static_cast<int>(i);
        return -1;
    }
};

struct Program {
    std::vector<std::unique_ptr<StructDecl>> structs;
    std::vector<std::unique_ptr<FnDecl>> fns;
    const FnDecl* mainFn = nullptr;  // set by the checker
};

// -------------------------------------------------------------- utilities ---

// Checked downcasts: look at `kind` first, then use as<T>().
template <class T, class B>
T& as(B& node) { return static_cast<T&>(node); }
template <class T, class B>
const T& as(const B& node) { return static_cast<const T&>(node); }

const char* toString(UnaryOp op);
const char* toString(BinaryOp op);
const char* toString(AssignOp op);

}  // namespace garud
