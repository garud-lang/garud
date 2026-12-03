#include "garud/parser.hpp"

#include "garud/builtins.hpp"

namespace garud {

namespace {
constexpr int kMaxDepth = 200;

bool isCompare(TokenKind k) {
    return k == TokenKind::EqEq || k == TokenKind::NotEq || k == TokenKind::Lt || k == TokenKind::Le ||
           k == TokenKind::Gt || k == TokenKind::Ge;
}

BinaryOp compareOp(TokenKind k) {
    switch (k) {
        case TokenKind::EqEq: return BinaryOp::Eq;
        case TokenKind::NotEq: return BinaryOp::Ne;
        case TokenKind::Lt: return BinaryOp::Lt;
        case TokenKind::Le: return BinaryOp::Le;
        case TokenKind::Gt: return BinaryOp::Gt;
        default: return BinaryOp::Ge;
    }
}

bool isAssignOp(TokenKind k) {
    return k == TokenKind::Assign || k == TokenKind::PlusEq || k == TokenKind::MinusEq ||
           k == TokenKind::StarEq || k == TokenKind::SlashEq || k == TokenKind::PercentEq;
}

AssignOp assignOp(TokenKind k) {
    switch (k) {
        case TokenKind::PlusEq: return AssignOp::Add;
        case TokenKind::MinusEq: return AssignOp::Sub;
        case TokenKind::StarEq: return AssignOp::Mul;
        case TokenKind::SlashEq: return AssignOp::Div;
        case TokenKind::PercentEq: return AssignOp::Rem;
        default: return AssignOp::Set;
    }
}

Span endOf(Span s) { return Span{s.line, s.col + s.len, 1}; }
}  // namespace

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {
    if (tokens_.empty() || tokens_.back().kind != TokenKind::Eof) {
        Token eof;
        eof.kind = TokenKind::Eof;
        if (!tokens_.empty()) eof.span = endOf(tokens_.back().span);
        else eof.span = Span{1, 1, 1};
        tokens_.push_back(eof);
    }
}

// ---------------------------------------------------------------- helpers ---

const Token& Parser::peek(size_t ahead) const {
    const size_t i = pos_ + ahead;
    return i < tokens_.size() ? tokens_[i] : tokens_.back();
}

const Token& Parser::previous() const { return tokens_[pos_ == 0 ? 0 : pos_ - 1]; }

const Token& Parser::advance() {
    if (peek().kind != TokenKind::Eof) ++pos_;
    return previous();
}

bool Parser::check(TokenKind kind) const { return peek().kind == kind; }

bool Parser::match(TokenKind kind) {
    if (!check(kind)) return false;
    advance();
    return true;
}

Span Parser::endOfPrevious() const { return endOf(previous().span); }

void Parser::errorExpected(const std::string& what, const std::string& label) const {
    Diagnostic(Phase::Parse, "E0111", peek().span, "expected " + what + ", found " + describeToken(peek()))
        .label(label.empty() ? "expected " + what + " here" : label)
        .raise();
}

const Token& Parser::expect(TokenKind kind, const std::string& context) {
    if (check(kind)) return advance();
    std::string what = tokenKindName(kind);
    if (!context.empty()) what += " " + context;
    errorExpected(what);
}

void Parser::expectSemicolon() {
    // A newline (or the end of the block) ends a statement; `;` is accepted and is needed only to put two statements on one line.
    if (match(TokenKind::Semi)) return;
    if (check(TokenKind::RBrace) || check(TokenKind::Eof)) return;
    if (pos_ > 0 && peek().span.line > previous().span.line) return;
    Diagnostic(Phase::Parse, "E0112", previous().span, "statements on one line must be separated")
        .label("expected a newline or `;` after this")
        .help("put the next statement on a new line, or end this one with `;`")
        .raise();
}

std::string Parser::expectIdentifier(const char* what, Span* span) {
    if (!check(TokenKind::Ident)) {
        if (peek().kind >= TokenKind::KwTask && peek().kind <= TokenKind::KwAs)
            Diagnostic(Phase::Parse, "E0111", peek().span,
                       std::string("expected ") + what + ", found keyword " + describeToken(peek()))
                .label("a keyword cannot be used as a name")
                .raise();
        errorExpected(what);
    }
    const Token& t = advance();
    if (span) *span = t.span;
    return t.text;
}

namespace {
// Counts nesting; restores the previous depth when it goes out of scope.
struct DepthGuard {
    int& depth;
    int saved;
    DepthGuard(int& d, Span where) : depth(d), saved(d) { bump(where); }
    ~DepthGuard() { depth = saved; }
    void bump(Span where) {
        if (++depth > kMaxDepth)
            Diagnostic(Phase::Parse, "E0120", where, "code is nested too deeply")
                .label("more than 200 levels deep here")
                .help("split the code into smaller functions or simplify the expression")
                .raise();
    }
};
}  // namespace

// ----------------------------------------------------------- declarations ---

Program Parser::parseProgram() {
    Program prog;
    while (!check(TokenKind::Eof)) {
        if (check(TokenKind::KwTask)) {
            prog.fns.push_back(parseFn());
        } else if (check(TokenKind::KwShape)) {
            prog.structs.push_back(parseStruct());
        } else if (check(TokenKind::RBrace)) {
            Diagnostic(Phase::Parse, "E0111", peek().span, "unexpected closing brace `}`")
                .label("there is no open block to close")
                .help("remove this `}`, or add the `{` it belongs to")
                .raise();
        } else {
            Diagnostic(Phase::Parse, "E0114", peek().span,
                       "expected `task` or `shape`, found " + describeToken(peek()))
                .label("only declarations are allowed outside functions")
                .help("move this code into a function, for example `task main() { ... }`")
                .raise();
        }
    }
    return prog;
}

std::unique_ptr<FnDecl> Parser::parseFn() {
    expect(TokenKind::KwTask);
    auto fn = std::make_unique<FnDecl>();
    fn->name = expectIdentifier("a function name", &fn->span);
    fn->retSpan = fn->span;
    expect(TokenKind::LParen);
    while (!check(TokenKind::RParen)) {
        Param p;
        p.isMut = match(TokenKind::KwVar);
        p.name = expectIdentifier("a parameter name", &p.span);
        expect(TokenKind::Colon, "after the parameter name");
        p.type = parseType(&p.typeSpan);
        fn->params.push_back(std::move(p));
        if (!match(TokenKind::Comma)) break;
    }
    expect(TokenKind::RParen);
    if (match(TokenKind::KwGives)) fn->ret = parseType(&fn->retSpan);
    fn->body = parseBlock();
    return fn;
}

std::unique_ptr<StructDecl> Parser::parseStruct() {
    expect(TokenKind::KwShape);
    auto st = std::make_unique<StructDecl>();
    st->name = expectIdentifier("a struct name", &st->span);
    const Token& open = expect(TokenKind::LBrace);
    const Span openSpan = open.span;
    while (!check(TokenKind::RBrace)) {
        if (check(TokenKind::Eof))
            Diagnostic(Phase::Parse, "E0113", openSpan, "this `{` is never closed")
                .label("the struct body starts here")
                .help("add a matching `}`")
                .raise();
        FieldDecl f;
        f.name = expectIdentifier("a field name", &f.span);
        expect(TokenKind::Colon, "after the field name");
        f.type = parseType(&f.typeSpan);
        st->fields.push_back(std::move(f));
        match(TokenKind::Comma);
    }
    expect(TokenKind::RBrace);
    return st;
}

TypePtr Parser::parseType(Span* span) {
    DepthGuard guard(depth_, peek().span);
    const Span start = peek().span;
    TypePtr result;
    Span end = start;
    if (match(TokenKind::LBracket)) {
        TypePtr elem = parseType();
        end = expect(TokenKind::RBracket, "to close the array type").span;
        result = Type::array(std::move(elem));
    } else {
        std::string name = expectIdentifier("a type");
        end = previous().span;
        if (name == "int") result = Type::intT();
        else if (name == "float") result = Type::floatT();
        else if (name == "bool") result = Type::boolT();
        else if (name == "string") result = Type::stringT();
        else result = Type::structT(std::move(name));
    }
    if (span) *span = joinSpans(start, end);
    return result;
}

// ------------------------------------------------------------- statements ---

Block Parser::parseBlock() {
    const Span open = expect(TokenKind::LBrace, "to start a block").span;
    DepthGuard guard(depth_, open);
    Block stmts;
    while (!check(TokenKind::RBrace)) {
        if (check(TokenKind::Eof))
            Diagnostic(Phase::Parse, "E0113", open, "this `{` is never closed")
                .label("the block starts here")
                .help("add a matching `}`")
                .raise();
        stmts.push_back(parseStatement());
    }
    advance();  // `}`
    return stmts;
}

StmtPtr Parser::parseStatement() {
    switch (peek().kind) {
        case TokenKind::KwKeep: return parseLet();
        case TokenKind::KwVar: return parseLet();
        case TokenKind::KwWhen: return parseIf();
        case TokenKind::KwDuring: return parseWhile();
        case TokenKind::KwRepeat: return parseLoop();
        case TokenKind::KwEach: return parseFor();
        case TokenKind::KwYield: return parseReturn();
        case TokenKind::KwStop: {
            auto s = std::make_unique<BreakStmt>(advance().span);
            expectSemicolon();
            return s;
        }
        case TokenKind::KwSkip: {
            auto s = std::make_unique<ContinueStmt>(advance().span);
            expectSemicolon();
            return s;
        }
        case TokenKind::KwTask:
        case TokenKind::KwShape:
            Diagnostic(Phase::Parse, "E0115", peek().span,
                       std::string("`") + (check(TokenKind::KwTask) ? "task" : "shape") + "` declaration inside a block")
                .label("declarations are only allowed at the top level")
                .help("move it out of the surrounding function")
                .raise();
        default: return parseSimpleStatement();
    }
}

StmtPtr Parser::parseLet() {
    const bool varStyle = match(TokenKind::KwVar);
    if (!varStyle) expect(TokenKind::KwKeep);
    auto let = std::make_unique<LetStmt>(Span{});
    let->isMut = varStyle;
    let->name = expectIdentifier("a variable name", &let->span);
    if (match(TokenKind::Colon)) let->declared = parseType(&let->typeSpan);
    if (!check(TokenKind::Assign)) {
        Diagnostic(Phase::Parse, "E0111", peek().span, "expected `=`, found " + describeToken(peek()))
            .label("a variable needs an initial value")
            .help("write `keep " + let->name + " = <value>`")
            .raise();
    }
    advance();
    let->init = parseExpr();
    expectSemicolon();
    return let;
}

ExprPtr Parser::parseCondition() {
    const bool saved = noStructLiteral_;
    noStructLiteral_ = true;
    ExprPtr e = parseExpr();
    noStructLiteral_ = saved;
    return e;
}

StmtPtr Parser::parseIf() {
    auto st = std::make_unique<IfStmt>(advance().span);
    for (;;) {
        IfBranch br;
        br.cond = parseCondition();
        br.body = parseBlock();
        st->branches.push_back(std::move(br));
        if (!match(TokenKind::KwOtherwise)) break;
        if (match(TokenKind::KwWhen)) continue;
        st->elseBody = parseBlock();
        break;
    }
    return st;
}

StmtPtr Parser::parseWhile() {
    auto st = std::make_unique<WhileStmt>(advance().span);
    st->cond = parseCondition();
    st->body = parseBlock();
    return st;
}

StmtPtr Parser::parseLoop() {
    auto st = std::make_unique<LoopStmt>(advance().span);
    st->body = parseBlock();
    return st;
}

StmtPtr Parser::parseFor() {
    expect(TokenKind::KwEach);
    auto st = std::make_unique<ForStmt>(Span{});
    st->var = expectIdentifier("a loop variable name", &st->span);
    expect(TokenKind::KwIn, "after the loop variable");
    const bool saved = noStructLiteral_;
    noStructLiteral_ = true;
    st->from = parseExpr();
    if (check(TokenKind::KwTo) || check(TokenKind::KwThrough)) {
        st->inclusive = advance().kind == TokenKind::KwThrough;
        st->to = parseExpr();
    }
    noStructLiteral_ = saved;
    st->body = parseBlock();
    return st;
}

StmtPtr Parser::parseReturn() {
    auto st = std::make_unique<ReturnStmt>(advance().span);
    if (!check(TokenKind::Semi)) st->value = parseExpr();
    expectSemicolon();
    return st;
}

StmtPtr Parser::parseSimpleStatement() {
    ExprPtr expr = parseExpr();
    if (isAssignOp(peek().kind)) {
        if (expr->kind != ExprKind::Var && expr->kind != ExprKind::Index && expr->kind != ExprKind::Field)
            Diagnostic(Phase::Parse, "E0117", expr->full, "invalid left-hand side of assignment")
                .label("cannot assign to this expression")
                .help("assign to a variable, an item `a[i]` or a field `p.x`")
                .raise();
        const Token& op = advance();
        auto st = std::make_unique<AssignStmt>(op.span);
        st->op = assignOp(op.kind);
        st->target = std::move(expr);
        st->value = parseExpr();
        expectSemicolon();
        return st;
    }
    if (expr->kind != ExprKind::Call) {
        Diagnostic d(Phase::Parse, "E0118", expr->full, "expression statement has no effect");
        d.label("this value is computed and then thrown away");
        if (expr->kind == ExprKind::Binary && as<BinaryExpr>(*expr).op == BinaryOp::Eq)
            d.help("did you mean to assign? use `=` instead of `==`");
        else
            d.help("only function calls can be used as statements; store the value with `keep` or remove it");
        d.raise();
    }
    auto st = std::make_unique<ExprStmt>(expr->full, std::move(expr));
    expectSemicolon();
    return st;
}

// ------------------------------------------------------------ expressions ---

ExprPtr Parser::parseExpr() {
    DepthGuard guard(depth_, peek().span);
    return parseOr();
}

namespace {
ExprPtr makeBinary(Span opSpan, BinaryOp op, ExprPtr l, ExprPtr r) {
    const Span full = joinSpans(l->full, r->full);
    auto e = std::make_unique<BinaryExpr>(opSpan, op, std::move(l), std::move(r));
    e->full = full;
    return e;
}
}  // namespace

ExprPtr Parser::parseOr() {
    DepthGuard guard(depth_, peek().span);
    ExprPtr lhs = parseAnd();
    while (check(TokenKind::KwOr)) {
        const Span op = advance().span;
        guard.bump(op);
        lhs = makeBinary(op, BinaryOp::Or, std::move(lhs), parseAnd());
    }
    return lhs;
}

ExprPtr Parser::parseAnd() {
    DepthGuard guard(depth_, peek().span);
    ExprPtr lhs = parseComparison();
    while (check(TokenKind::KwAnd)) {
        const Span op = advance().span;
        guard.bump(op);
        lhs = makeBinary(op, BinaryOp::And, std::move(lhs), parseComparison());
    }
    return lhs;
}

ExprPtr Parser::parseComparison() {
    ExprPtr lhs = parseAdditive();
    if (!isCompare(peek().kind)) return lhs;
    const Token opTok = advance();
    ExprPtr rhs = parseAdditive();
    if (isCompare(peek().kind))
        Diagnostic(Phase::Parse, "E0116", peek().span, "comparison operators cannot be chained")
            .label("this comparison follows another one")
            .secondary(opTok.span, "the first comparison")
            .help("combine comparisons with `and`, for example `a < b and b < c`")
            .raise();
    return makeBinary(opTok.span, compareOp(opTok.kind), std::move(lhs), std::move(rhs));
}

ExprPtr Parser::parseAdditive() {
    DepthGuard guard(depth_, peek().span);
    ExprPtr lhs = parseMultiplicative();
    while (check(TokenKind::Plus) || check(TokenKind::Minus)) {
        const Token op = advance();
        guard.bump(op.span);
        lhs = makeBinary(op.span, op.kind == TokenKind::Plus ? BinaryOp::Add : BinaryOp::Sub, std::move(lhs),
                         parseMultiplicative());
    }
    return lhs;
}

ExprPtr Parser::parseMultiplicative() {
    DepthGuard guard(depth_, peek().span);
    ExprPtr lhs = parseCast();
    while (check(TokenKind::Star) || check(TokenKind::Slash) || check(TokenKind::Percent)) {
        const Token op = advance();
        guard.bump(op.span);
        const BinaryOp bop = op.kind == TokenKind::Star ? BinaryOp::Mul
                             : op.kind == TokenKind::Slash ? BinaryOp::Div : BinaryOp::Rem;
        lhs = makeBinary(op.span, bop, std::move(lhs), parseCast());
    }
    return lhs;
}

ExprPtr Parser::parseCast() {
    DepthGuard guard(depth_, peek().span);
    ExprPtr e = parseUnary();
    while (check(TokenKind::KwAs)) {
        const Span asSpan = advance().span;
        guard.bump(asSpan);
        Span typeSpan;
        TypePtr target = parseType(&typeSpan);
        const Span full = joinSpans(e->full, typeSpan);
        e = std::make_unique<CastExpr>(asSpan, std::move(e), std::move(target));
        e->full = full;
    }
    return e;
}

ExprPtr Parser::parseUnary() {
    if (check(TokenKind::Minus) || check(TokenKind::KwNot)) {
        DepthGuard guard(depth_, peek().span);
        const Token op = advance();
        ExprPtr operand = parseUnary();
        const Span full = joinSpans(op.span, operand->full);
        auto e = std::make_unique<UnaryExpr>(op.span, op.kind == TokenKind::Minus ? UnaryOp::Neg : UnaryOp::Not,
                                             std::move(operand));
        e->full = full;
        return e;
    }
    return parsePostfix();
}

ExprPtr Parser::parsePostfix() {
    DepthGuard guard(depth_, peek().span);
    ExprPtr e = parsePrimary();
    for (;;) {
        if (check(TokenKind::LParen)) {
            const Span open = peek().span;
            if (e->kind != ExprKind::Var)
                Diagnostic(Phase::Parse, "E0119", e->full, "this expression cannot be called")
                    .label("only a function name can be followed by `(...)`")
                    .secondary(open, "call starts here")
                    .raise();
            advance();
            guard.bump(open);
            const bool saved = noStructLiteral_;
            noStructLiteral_ = false;
            std::vector<ExprPtr> args;
            while (!check(TokenKind::RParen)) {
                args.push_back(parseExpr());
                if (!match(TokenKind::Comma)) break;
            }
            noStructLiteral_ = saved;
            const Span close = expect(TokenKind::RParen, "to close the argument list").span;
            const Span full = joinSpans(e->full, close);
            auto call = std::make_unique<CallExpr>(e->span, as<VarExpr>(*e).name, std::move(args));
            call->full = full;
            e = std::move(call);
        } else if (check(TokenKind::LBracket)) {
            const Span open = advance().span;
            guard.bump(open);
            const bool saved = noStructLiteral_;
            noStructLiteral_ = false;
            ExprPtr index = parseExpr();
            noStructLiteral_ = saved;
            const Span close = expect(TokenKind::RBracket, "to close the index").span;
            const Span full = joinSpans(e->full, close);
            auto ix = std::make_unique<IndexExpr>(open, std::move(e), std::move(index));
            ix->full = full;
            e = std::move(ix);
        } else if (check(TokenKind::Dot)) {
            advance();
            guard.bump(previous().span);
            Span nameSpan;
            std::string name = expectIdentifier("a field name after `.`", &nameSpan);
            const Span full = joinSpans(e->full, nameSpan);
            auto f = std::make_unique<FieldExpr>(nameSpan, std::move(e), std::move(name));
            f->full = full;
            e = std::move(f);
        } else {
            return e;
        }
    }
}

ExprPtr Parser::parsePrimary() {
    const Token& t = peek();
    switch (t.kind) {
        case TokenKind::Int: advance(); return std::make_unique<IntLit>(t.span, t.intValue);
        case TokenKind::Float: advance(); return std::make_unique<FloatLit>(t.span, t.floatValue);
        case TokenKind::String: advance(); return std::make_unique<StringLit>(t.span, t.text);
        case TokenKind::KwYes: advance(); return std::make_unique<BoolLit>(t.span, true);
        case TokenKind::KwNo: advance(); return std::make_unique<BoolLit>(t.span, false);
        case TokenKind::Ident:
            if (peek(1).kind == TokenKind::LBrace && !noStructLiteral_) return parseStructLiteral();
            advance();
            return std::make_unique<VarExpr>(t.span, t.text);
        case TokenKind::LParen: {
            const Span open = advance().span;
            const bool saved = noStructLiteral_;
            noStructLiteral_ = false;
            ExprPtr inner = parseExpr();
            noStructLiteral_ = saved;
            const Span close = expect(TokenKind::RParen, "to close the parenthesis").span;
            inner->full = joinSpans(open, close);
            return inner;
        }
        case TokenKind::LBracket: {
            const Span open = advance().span;
            const bool saved = noStructLiteral_;
            noStructLiteral_ = false;
            std::vector<ExprPtr> elems;
            while (!check(TokenKind::RBracket)) {
                elems.push_back(parseExpr());
                if (!match(TokenKind::Comma)) break;
            }
            noStructLiteral_ = saved;
            const Span close = expect(TokenKind::RBracket, "to close the array").span;
            auto arr = std::make_unique<ArrayLit>(open, std::move(elems));
            arr->full = joinSpans(open, close);
            return arr;
        }
        default: errorExpected("an expression", "expected an expression here");
    }
}

ExprPtr Parser::parseStructLiteral() {
    const Token nameTok = advance();
    auto lit = std::make_unique<StructLitExpr>(nameTok.span, nameTok.text);
    expect(TokenKind::LBrace);
    const bool saved = noStructLiteral_;
    noStructLiteral_ = false;
    while (!check(TokenKind::RBrace)) {
        FieldInit init;
        init.name = expectIdentifier("a field name", &init.span);
        expect(TokenKind::Colon, "after the field name");
        init.value = parseExpr();
        lit->fields.push_back(std::move(init));
        if (!match(TokenKind::Comma)) break;
    }
    noStructLiteral_ = saved;
    const Span close = expect(TokenKind::RBrace, "to close the struct literal").span;
    lit->full = joinSpans(nameTok.span, close);
    return lit;
}

}  // namespace garud
