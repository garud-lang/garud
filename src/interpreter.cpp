#include "garud/interpreter.hpp"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <unordered_map>

namespace garud {

namespace {

constexpr int kMaxCallDepth = 1000;

// ------------------------------------------------------------------ values ---
// Arrays and structs are both a shared vector of values. Copies share the vector
// and a writer clones it first (copy on write), which gives Garud its value semantics.
struct Value {
    enum class Kind : uint8_t { Unit, Int, Float, Bool, Str, List };
    Kind kind = Kind::Unit;
    int64_t i = 0;  // Int, Bool
    double f = 0.0;
    std::string s;
    std::shared_ptr<std::vector<Value>> list;

    static Value ofInt(int64_t v) { Value x; x.kind = Kind::Int; x.i = v; return x; }
    static Value ofFloat(double v) { Value x; x.kind = Kind::Float; x.f = v; return x; }
    static Value ofBool(bool v) { Value x; x.kind = Kind::Bool; x.i = v ? 1 : 0; return x; }
    static Value ofStr(std::string v) { Value x; x.kind = Kind::Str; x.s = std::move(v); return x; }
    static Value ofList(std::vector<Value> v) {
        Value x;
        x.kind = Kind::List;
        x.list = std::make_shared<std::vector<Value>>(std::move(v));
        return x;
    }
};

void makeUnique(Value& v) {
    if (v.list.use_count() > 1) v.list = std::make_shared<std::vector<Value>>(*v.list);
}

bool valuesEqual(const Value& a, const Value& b) {
    if (a.kind != b.kind) return false;
    switch (a.kind) {
        case Value::Kind::Unit: return true;
        case Value::Kind::Int:
        case Value::Kind::Bool: return a.i == b.i;
        case Value::Kind::Float: return a.f == b.f;
        case Value::Kind::Str: return a.s == b.s;
        case Value::Kind::List: {
            if (a.list == b.list) return true;
            if (a.list->size() != b.list->size()) return false;
            for (size_t k = 0; k < a.list->size(); ++k)
                if (!valuesEqual((*a.list)[k], (*b.list)[k])) return false;
            return true;
        }
    }
    return false;
}

std::string formatFloat(double f) {
    if (std::isnan(f)) return "NaN";
    if (std::isinf(f)) return f < 0 ? "-inf" : "inf";
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, f);
    std::string s(buf, res.ptr);
    if (s.find_first_of(".eE") == std::string::npos) s += ".0";
    return s;
}

std::string quoteString(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        switch (c) {
            case '\n': out += "\\n"; break;
            case '\t': out += "\\t"; break;
            case '\r': out += "\\r"; break;
            case '\0': out += "\\0"; break;
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            default: out += c;
        }
    }
    return out + "\"";
}

bool isDigitChar(char c) { return c >= '0' && c <= '9'; }

// ------------------------------------------------------------- interpreter ---

class Interp {
public:
    Interp(const Program& prog, std::istream& in, std::ostream& out) : prog_(prog), in_(in), out_(out) {
        for (const auto& s : prog.structs) structs_[s->name] = s.get();
    }

    void run() { call(*prog_.mainFn, {}, Span{1, 1, 1}); }

private:
    enum class Flow { Normal, Break, Continue, Return };

    [[noreturn]] void fail(const char* code, Span span, const std::string& msg, const std::string& label) const {
        Diagnostic(Phase::Run, code, span, msg).label(label).raise();
    }

    // statements
    Flow execBlock(const Block& b);
    Flow exec(const Stmt& s);
    Flow execFor(const ForStmt& s);
    bool evalBool(const Expr& e) { return eval(e).i != 0; }

    // expressions
    Value eval(const Expr& e);
    const Value& evalRef(const Expr& e, Value& tmp);
    Value& place(const Expr& e);
    Value evalCall(const CallExpr& e);
    Value evalBuiltin(const CallExpr& e);
    Value call(const FnDecl& fn, std::vector<Value> args, Span at);
    Value evalCast(const CastExpr& e);
    Value binary(BinaryOp op, const Value& a, const Value& b, Span at);
    Value intOp(BinaryOp op, int64_t a, int64_t b, Span at);
    Value floatOp(BinaryOp op, double a, double b, Span at);
    int64_t checkedIndex(const Value& idx, size_t length, Span at) const;

    std::string format(const Value& v, const Type& t, bool top) const;

    const Program& prog_;
    std::istream& in_;
    std::ostream& out_;
    std::unordered_map<std::string, const StructDecl*> structs_;
    std::vector<Value>* frame_ = nullptr;
    Value ret_;
    int depth_ = 0;
};

// ---- formatting

std::string Interp::format(const Value& v, const Type& t, bool top) const {
    switch (t.kind) {
        case TypeKind::Int: return std::to_string(v.i);
        case TypeKind::Float: return formatFloat(v.f);
        case TypeKind::Bool: return v.i ? "true" : "false";
        case TypeKind::String: return top ? v.s : quoteString(v.s);
        case TypeKind::Array: {
            std::string out = "[";
            for (size_t k = 0; k < v.list->size(); ++k) {
                if (k) out += ", ";
                out += format((*v.list)[k], *t.elem, false);
            }
            return out + "]";
        }
        case TypeKind::Struct: {
            const StructDecl* d = structs_.at(t.name);
            if (d->fields.empty()) return t.name + " {}";
            std::string out = t.name + " { ";
            for (size_t k = 0; k < d->fields.size(); ++k) {
                if (k) out += ", ";
                out += d->fields[k].name + ": " + format((*v.list)[k], *d->fields[k].type, false);
            }
            return out + " }";
        }
        case TypeKind::Void: return "";
    }
    return "";
}

// ---- statements

Interp::Flow Interp::execBlock(const Block& b) {
    for (const auto& s : b) {
        Flow f = exec(*s);
        if (f != Flow::Normal) return f;
    }
    return Flow::Normal;
}

Interp::Flow Interp::exec(const Stmt& s) {
    switch (s.kind) {
        case StmtKind::Let: {
            const auto& l = as<LetStmt>(s);
            (*frame_)[l.slot] = eval(*l.init);
            return Flow::Normal;
        }
        case StmtKind::Assign: {
            const auto& a = as<AssignStmt>(s);
            Value v = eval(*a.value);
            Value& dst = place(*a.target);
            if (a.op == AssignOp::Set) {
                dst = std::move(v);
            } else {
                BinaryOp op = BinaryOp::Add;
                switch (a.op) {
                    case AssignOp::Sub: op = BinaryOp::Sub; break;
                    case AssignOp::Mul: op = BinaryOp::Mul; break;
                    case AssignOp::Div: op = BinaryOp::Div; break;
                    case AssignOp::Rem: op = BinaryOp::Rem; break;
                    default: break;
                }
                dst = binary(op, dst, v, a.span);
            }
            return Flow::Normal;
        }
        case StmtKind::Expr: eval(*as<ExprStmt>(s).expr); return Flow::Normal;
        case StmtKind::If: {
            const auto& i = as<IfStmt>(s);
            for (const auto& br : i.branches)
                if (evalBool(*br.cond)) return execBlock(br.body);
            if (i.elseBody) return execBlock(*i.elseBody);
            return Flow::Normal;
        }
        case StmtKind::While: {
            const auto& w = as<WhileStmt>(s);
            while (evalBool(*w.cond)) {
                Flow f = execBlock(w.body);
                if (f == Flow::Break) break;
                if (f == Flow::Return) return f;
            }
            return Flow::Normal;
        }
        case StmtKind::Loop: {
            const auto& l = as<LoopStmt>(s);
            for (;;) {
                Flow f = execBlock(l.body);
                if (f == Flow::Break) break;
                if (f == Flow::Return) return f;
            }
            return Flow::Normal;
        }
        case StmtKind::For: return execFor(as<ForStmt>(s));
        case StmtKind::Break: return Flow::Break;
        case StmtKind::Continue: return Flow::Continue;
        case StmtKind::Return: {
            const auto& r = as<ReturnStmt>(s);
            ret_ = r.value ? eval(*r.value) : Value();
            return Flow::Return;
        }
    }
    return Flow::Normal;
}

Interp::Flow Interp::execFor(const ForStmt& s) {
    Value& var = (*frame_)[s.slot];
    if (s.to) {
        const int64_t from = eval(*s.from).i;
        const int64_t to = eval(*s.to).i;
        if (s.inclusive ? from > to : from >= to) return Flow::Normal;
        for (int64_t k = from;; ++k) {
            (*frame_)[s.slot] = Value::ofInt(k);
            Flow f = execBlock(s.body);
            if (f == Flow::Break) break;
            if (f == Flow::Return) return f;
            if (s.inclusive ? k == to : k + 1 == to) break;
        }
        return Flow::Normal;
    }
    (void)var;
    const Value arr = eval(*s.from);  // a snapshot: changes to the variable inside the loop do not affect it
    for (size_t k = 0; k < arr.list->size(); ++k) {
        (*frame_)[s.slot] = (*arr.list)[k];
        Flow f = execBlock(s.body);
        if (f == Flow::Break) break;
        if (f == Flow::Return) return f;
    }
    return Flow::Normal;
}

// ---- places

int64_t Interp::checkedIndex(const Value& idx, size_t length, Span at) const {
    if (idx.i < 0 || static_cast<uint64_t>(idx.i) >= length)
        fail("E0503", at, "index out of bounds",
             "the index is " + std::to_string(idx.i) + " but the length is " + std::to_string(length));
    return idx.i;
}

Value& Interp::place(const Expr& e) {
    switch (e.kind) {
        case ExprKind::Var: return (*frame_)[as<VarExpr>(e).slot];
        case ExprKind::Index: {
            const auto& ix = as<IndexExpr>(e);
            Value& base = place(*ix.base);
            const Value idx = eval(*ix.index);
            makeUnique(base);
            const int64_t k = checkedIndex(idx, base.list->size(), ix.index->full);
            return (*base.list)[static_cast<size_t>(k)];
        }
        case ExprKind::Field: {
            const auto& f = as<FieldExpr>(e);
            Value& base = place(*f.base);
            makeUnique(base);
            return (*base.list)[static_cast<size_t>(f.fieldIndex)];
        }
        default: break;
    }
    fail("E0404", e.full, "cannot modify this value", "not a place");  // unreachable after checking
}

// ---- expressions

const Value& Interp::evalRef(const Expr& e, Value& tmp) {
    if (e.kind == ExprKind::Var) return (*frame_)[as<VarExpr>(e).slot];
    tmp = eval(e);
    return tmp;
}

Value Interp::eval(const Expr& e) {
    switch (e.kind) {
        case ExprKind::Int: return Value::ofInt(as<IntLit>(e).value);
        case ExprKind::Float: return Value::ofFloat(as<FloatLit>(e).value);
        case ExprKind::String: return Value::ofStr(as<StringLit>(e).value);
        case ExprKind::Bool: return Value::ofBool(as<BoolLit>(e).value);
        case ExprKind::Array: {
            const auto& a = as<ArrayLit>(e);
            std::vector<Value> items;
            items.reserve(a.elements.size());
            for (const auto& el : a.elements) items.push_back(eval(*el));
            return Value::ofList(std::move(items));
        }
        case ExprKind::Var: return (*frame_)[as<VarExpr>(e).slot];
        case ExprKind::Unary: {
            const auto& u = as<UnaryExpr>(e);
            Value v = eval(*u.operand);
            if (u.op == UnaryOp::Not) return Value::ofBool(v.i == 0);
            if (v.kind == Value::Kind::Float) return Value::ofFloat(-v.f);
            if (v.i == std::numeric_limits<int64_t>::min())
                fail("E0502", u.span, "integer overflow", "negating the smallest `int` does not fit into `int`");
            return Value::ofInt(-v.i);
        }
        case ExprKind::Binary: {
            const auto& b = as<BinaryExpr>(e);
            if (b.op == BinaryOp::And) return Value::ofBool(evalBool(*b.lhs) && evalBool(*b.rhs));
            if (b.op == BinaryOp::Or) return Value::ofBool(evalBool(*b.lhs) || evalBool(*b.rhs));
            Value l = eval(*b.lhs);
            Value r = eval(*b.rhs);
            return binary(b.op, l, r, b.span);
        }
        case ExprKind::Call: return evalCall(as<CallExpr>(e));
        case ExprKind::Index: {
            const auto& ix = as<IndexExpr>(e);
            Value tmp;
            const Value& base = evalRef(*ix.base, tmp);
            const Value idx = eval(*ix.index);
            if (base.kind == Value::Kind::Str) {
                const int64_t k = checkedIndex(idx, base.s.size(), ix.index->full);
                return Value::ofStr(std::string(1, base.s[static_cast<size_t>(k)]));
            }
            const int64_t k = checkedIndex(idx, base.list->size(), ix.index->full);
            return (*base.list)[static_cast<size_t>(k)];
        }
        case ExprKind::Field: {
            const auto& f = as<FieldExpr>(e);
            Value tmp;
            const Value& base = evalRef(*f.base, tmp);
            return (*base.list)[static_cast<size_t>(f.fieldIndex)];
        }
        case ExprKind::StructLit: {
            const auto& s = as<StructLitExpr>(e);
            std::vector<Value> fields(s.decl->fields.size());
            for (size_t k = 0; k < s.fields.size(); ++k) fields[static_cast<size_t>(s.order[k])] = eval(*s.fields[k].value);
            return Value::ofList(std::move(fields));
        }
        case ExprKind::Cast: return evalCast(as<CastExpr>(e));
    }
    return Value();
}

Value Interp::intOp(BinaryOp op, int64_t a, int64_t b, Span at) {
    int64_t r = 0;
    switch (op) {
        case BinaryOp::Add:
            if (__builtin_add_overflow(a, b, &r)) fail("E0502", at, "integer overflow", "this addition does not fit into `int`");
            return Value::ofInt(r);
        case BinaryOp::Sub:
            if (__builtin_sub_overflow(a, b, &r)) fail("E0502", at, "integer overflow", "this subtraction does not fit into `int`");
            return Value::ofInt(r);
        case BinaryOp::Mul:
            if (__builtin_mul_overflow(a, b, &r)) fail("E0502", at, "integer overflow", "this multiplication does not fit into `int`");
            return Value::ofInt(r);
        case BinaryOp::Div:
            if (b == 0) fail("E0501", at, "division by zero", "the divisor is 0");
            if (a == std::numeric_limits<int64_t>::min() && b == -1)
                fail("E0502", at, "integer overflow", "this division does not fit into `int`");
            return Value::ofInt(a / b);
        case BinaryOp::Rem:
            if (b == 0) fail("E0501", at, "division by zero", "the divisor is 0");
            if (b == -1) return Value::ofInt(0);
            return Value::ofInt(a % b);
        case BinaryOp::Lt: return Value::ofBool(a < b);
        case BinaryOp::Le: return Value::ofBool(a <= b);
        case BinaryOp::Gt: return Value::ofBool(a > b);
        case BinaryOp::Ge: return Value::ofBool(a >= b);
        default: break;
    }
    return Value();
}

Value Interp::floatOp(BinaryOp op, double a, double b, Span at) {
    switch (op) {
        case BinaryOp::Add: return Value::ofFloat(a + b);
        case BinaryOp::Sub: return Value::ofFloat(a - b);
        case BinaryOp::Mul: return Value::ofFloat(a * b);
        case BinaryOp::Div:
            if (b == 0.0) fail("E0501", at, "division by zero", "the divisor is 0.0");
            return Value::ofFloat(a / b);
        case BinaryOp::Lt: return Value::ofBool(a < b);
        case BinaryOp::Le: return Value::ofBool(a <= b);
        case BinaryOp::Gt: return Value::ofBool(a > b);
        case BinaryOp::Ge: return Value::ofBool(a >= b);
        default: break;
    }
    return Value();
}

Value Interp::binary(BinaryOp op, const Value& a, const Value& b, Span at) {
    if (op == BinaryOp::Eq) return Value::ofBool(valuesEqual(a, b));
    if (op == BinaryOp::Ne) return Value::ofBool(!valuesEqual(a, b));
    switch (a.kind) {
        case Value::Kind::Int: return intOp(op, a.i, b.i, at);
        case Value::Kind::Float: return floatOp(op, a.f, b.f, at);
        case Value::Kind::Str: {
            if (op == BinaryOp::Add) return Value::ofStr(a.s + b.s);
            const int c = a.s.compare(b.s);
            switch (op) {
                case BinaryOp::Lt: return Value::ofBool(c < 0);
                case BinaryOp::Le: return Value::ofBool(c <= 0);
                case BinaryOp::Gt: return Value::ofBool(c > 0);
                default: return Value::ofBool(c >= 0);
            }
        }
        default: break;
    }
    return Value();
}

Value Interp::evalCast(const CastExpr& e) {
    const Value v = eval(*e.operand);
    const TypeKind from = e.operand->type->kind;
    switch (e.target->kind) {
        case TypeKind::Float:
            if (from == TypeKind::Int) return Value::ofFloat(static_cast<double>(v.i));
            {  // string -> float
                const std::string& s = v.s;
                size_t k = 0;
                const size_t n = s.size();
                auto digits = [&] {
                    const size_t start = k;
                    while (k < n && isDigitChar(s[k])) ++k;
                    return k > start;
                };
                bool ok = true;
                if (k < n && (s[k] == '+' || s[k] == '-')) ++k;
                ok = digits();
                if (ok && k < n && s[k] == '.') { ++k; ok = digits(); }
                if (ok && k < n && (s[k] == 'e' || s[k] == 'E')) {
                    ++k;
                    if (k < n && (s[k] == '+' || s[k] == '-')) ++k;
                    ok = digits();
                }
                double r = 0;
                if (ok && k == n) {
                    r = std::strtod(s.c_str(), nullptr);
                    if (!std::isfinite(r)) ok = false;
                } else {
                    ok = false;
                }
                if (!ok)
                    fail("E0505", e.full, "invalid text conversion",
                         "cannot convert " + quoteString(s) + " to `float`");
                return Value::ofFloat(r);
            }
        case TypeKind::Int:
            if (from == TypeKind::Bool) return Value::ofInt(v.i);
            if (from == TypeKind::Float) {
                if (!(v.f >= -9223372036854775808.0 && v.f < 9223372036854775808.0))
                    fail("E0509", e.full, "float out of range for `int`",
                         formatFloat(v.f) + " cannot be converted to `int`");
                return Value::ofInt(static_cast<int64_t>(v.f));
            }
            {  // string -> int
                const std::string& s = v.s;
                size_t k = 0;
                if (k < s.size() && (s[k] == '+' || s[k] == '-')) ++k;
                bool ok = k < s.size();
                for (size_t j = k; j < s.size() && ok; ++j) ok = isDigitChar(s[j]);
                int64_t r = 0;
                bool range = true;
                if (ok) {
                    const char* begin = s.data() + (s[0] == '+' ? 1 : 0);
                    auto res = std::from_chars(begin, s.data() + s.size(), r);
                    range = res.ec == std::errc();
                }
                if (!ok || !range)
                    fail("E0505", e.full, "invalid text conversion",
                         ok ? quoteString(s) + " does not fit into `int`" : "cannot convert " + quoteString(s) + " to `int`");
                return Value::ofInt(r);
            }
        case TypeKind::String:
            if (from == TypeKind::Int) return Value::ofStr(std::to_string(v.i));
            if (from == TypeKind::Float) return Value::ofStr(formatFloat(v.f));
            return Value::ofStr(v.i ? "true" : "false");
        default: break;
    }
    return Value();
}

Value Interp::call(const FnDecl& fn, std::vector<Value> args, Span at) {
    if (depth_ >= kMaxCallDepth)
        fail("E0507", at, "recursion limit reached",
             "more than " + std::to_string(kMaxCallDepth) + " nested calls; is the base case missing?");
    ++depth_;
    std::vector<Value> frame(static_cast<size_t>(fn.slotCount));
    for (size_t k = 0; k < args.size(); ++k) frame[k] = std::move(args[k]);
    std::vector<Value>* saved = frame_;
    frame_ = &frame;
    ret_ = Value();
    execBlock(fn.body);
    frame_ = saved;
    --depth_;
    Value result = std::move(ret_);
    ret_ = Value();
    return result;
}

Value Interp::evalCall(const CallExpr& e) {
    if (e.builtin) return evalBuiltin(e);
    std::vector<Value> args;
    args.reserve(e.args.size());
    for (const auto& a : e.args) args.push_back(eval(*a));
    return call(*e.fn, std::move(args), e.span);
}

Value Interp::evalBuiltin(const CallExpr& e) {
    switch (*e.builtin) {
        case Builtin::Show:
        case Builtin::Write: {
            if (!e.args.empty()) {
                const Value v = eval(*e.args[0]);
                out_ << format(v, *e.args[0]->type, true);
            }
            if (*e.builtin == Builtin::Write) out_ << '\n';
            return Value();
        }
        case Builtin::Size: {
            Value tmp;
            const Value& v = evalRef(*e.args[0], tmp);
            return Value::ofInt(static_cast<int64_t>(v.kind == Value::Kind::Str ? v.s.size() : v.list->size()));
        }
        case Builtin::Append: {
            Value item = eval(*e.args[1]);
            Value& arr = place(*e.args[0]);
            makeUnique(arr);
            arr.list->push_back(std::move(item));
            return Value();
        }
        case Builtin::Take: {
            Value& arr = place(*e.args[0]);
            if (arr.list->empty()) fail("E0504", e.span, "take from an empty array", "the array has no items");
            makeUnique(arr);
            Value last = std::move(arr.list->back());
            arr.list->pop_back();
            return last;
        }
        case Builtin::Read: {
            out_.flush();
            std::string line;
            if (!std::getline(in_, line)) fail("E0508", e.span, "end of input", "there is no more input to read");
            if (!line.empty() && line.back() == '\r') line.pop_back();
            return Value::ofStr(std::move(line));
        }
        case Builtin::Root: {
            const Value v = eval(*e.args[0]);
            if (v.f < 0) fail("E0506", e.args[0]->full, "square root of a negative number", "the value is " + formatFloat(v.f));
            return Value::ofFloat(std::sqrt(v.f));
        }
        case Builtin::Magnitude: {
            const Value v = eval(*e.args[0]);
            if (v.kind == Value::Kind::Float) return Value::ofFloat(std::fabs(v.f));
            if (v.i == std::numeric_limits<int64_t>::min())
                fail("E0502", e.span, "integer overflow", "the absolute value of the smallest `int` does not fit into `int`");
            return Value::ofInt(v.i < 0 ? -v.i : v.i);
        }
    }
    return Value();
}

}  // namespace

void runProgram(const Program& program, std::istream& in, std::ostream& out) {
    Interp(program, in, out).run();
}

}  // namespace garud
