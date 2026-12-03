#include "garud/lexer.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>

namespace garud {

namespace {
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isAlpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
bool isAlnum(char c) { return isAlpha(c) || isDigit(c); }
}  // namespace

Lexer::Lexer(std::string_view source) : src_(source) {}

bool Lexer::atEnd() const { return pos_ >= src_.size(); }
char Lexer::peek(size_t ahead) const { return pos_ + ahead < src_.size() ? src_[pos_ + ahead] : '\0'; }
Span Lexer::here() const { return Span{line_, col_}; }

char Lexer::advance() {
    char c = src_[pos_++];
    if (c == '\n') { ++line_; col_ = 1; } else { ++col_; }
    return c;
}

bool Lexer::match(char expected) {
    if (atEnd() || src_[pos_] != expected) return false;
    advance();
    return true;
}

Token Lexer::make(TokenKind kind, Span span, std::string text) {
    Token t;
    t.kind = kind;
    t.span = span;
    t.text = std::move(text);
    return t;
}

void Lexer::skipTrivia() {
    for (;;) {
        char c = peek();
        if (atEnd()) return;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else if (c == '/' && peek(1) == '/') {
            while (!atEnd() && peek() != '\n') advance();
        } else if (c == '/' && peek(1) == '*') {
            Span start = here();
            advance(); advance();
            while (!(peek() == '*' && peek(1) == '/')) {
                if (atEnd())
                    Diagnostic(Phase::Lex, "E0106", Span{start.line, start.col, 2}, "unterminated block comment")
                        .label("comment starts here")
                        .help("close the comment with `*/`")
                        .raise();
                advance();
            }
            advance(); advance();
        } else {
            return;
        }
    }
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> out;
    for (;;) {
        skipTrivia();
        if (atEnd()) {
            out.push_back(make(TokenKind::Eof, here(), ""));
            return out;
        }
        Token t = next();
        if (line_ == t.span.line) t.span.len = std::max(1, col_ - t.span.col);
        out.push_back(std::move(t));
    }
}

Token Lexer::next() {
    const Span sp = here();
    const char c = peek();
    if (isDigit(c)) return number();
    if (isAlpha(c)) return identifier();
    if (c == '"') return string();

    advance();
    auto tok = [&](TokenKind k, const char* text) { return make(k, sp, text); };
    switch (c) {
        case '(': return tok(TokenKind::LParen, "(");
        case ')': return tok(TokenKind::RParen, ")");
        case '{': return tok(TokenKind::LBrace, "{");
        case '}': return tok(TokenKind::RBrace, "}");
        case '[': return tok(TokenKind::LBracket, "[");
        case ']': return tok(TokenKind::RBracket, "]");
        case ',': return tok(TokenKind::Comma, ",");
        case ':': return tok(TokenKind::Colon, ":");
        case ';': return tok(TokenKind::Semi, ";");
        case '.': return tok(TokenKind::Dot, ".");
        case '+': return match('=') ? tok(TokenKind::PlusEq, "+=") : tok(TokenKind::Plus, "+");
        case '-':
            return match('=') ? tok(TokenKind::MinusEq, "-=") : tok(TokenKind::Minus, "-");
        case '*': return match('=') ? tok(TokenKind::StarEq, "*=") : tok(TokenKind::Star, "*");
        case '/': return match('=') ? tok(TokenKind::SlashEq, "/=") : tok(TokenKind::Slash, "/");
        case '%': return match('=') ? tok(TokenKind::PercentEq, "%=") : tok(TokenKind::Percent, "%");
        case '=': return match('=') ? tok(TokenKind::EqEq, "==") : tok(TokenKind::Assign, "=");
        case '!':
            if (match('=')) return tok(TokenKind::NotEq, "!=");
            Diagnostic(Phase::Lex, "E0101", sp, "unexpected character `!`")
                .label("not an operator in Garud")
                .help("for a logical NOT use `not`; for \"not equal\" use `!=`")
                .raise();
        case '<': return match('=') ? tok(TokenKind::Le, "<=") : tok(TokenKind::Lt, "<");
        case '>': return match('=') ? tok(TokenKind::Ge, ">=") : tok(TokenKind::Gt, ">");
        case '&':
            Diagnostic(Phase::Lex, "E0101", sp, "unexpected character `&`")
                .label("not an operator in Garud")
                .help("for a logical AND use `and` (Garud has no references or bitwise operators)")
                .raise();
        case '|':
            Diagnostic(Phase::Lex, "E0101", sp, "unexpected character `|`")
                .label("not an operator in Garud")
                .help("for a logical OR use `or` (Garud has no bitwise operators)")
                .raise();
        default: break;
    }
    if (static_cast<unsigned char>(c) >= 0x80) {
        while (static_cast<unsigned char>(peek()) >= 0x80 && static_cast<unsigned char>(peek()) < 0xC0) advance();
        Diagnostic(Phase::Lex, "E0101", Span{sp.line, sp.col, col_ - sp.col}, "unexpected non-ASCII character")
            .label("only ASCII is allowed outside string literals")
            .help("names and operators must be ASCII; non-ASCII text is fine inside a string literal")
            .raise();
    }
    Diagnostic(Phase::Lex, "E0101", sp, std::string("unexpected character `") + c + "`")
        .label("not part of Garud syntax")
        .raise();
}

Token Lexer::number() {
    const Span sp = here();
    std::string digits;
    bool isFloat = false;

    auto eatDigits = [&] {
        for (;;) {
            if (isDigit(peek())) digits += advance();
            else if (peek() == '_' && isDigit(peek(1))) advance();  // 1_000_000
            else break;
        }
    };

    eatDigits();
    if (peek() == '.' && isDigit(peek(1))) {
        isFloat = true;
        digits += advance();
        eatDigits();
    }
    const bool signedExp = (peek(1) == '+' || peek(1) == '-') && isDigit(peek(2));
    if ((peek() == 'e' || peek() == 'E') && (isDigit(peek(1)) || signedExp)) {
        isFloat = true;
        digits += advance();
        if (peek() == '+' || peek() == '-') digits += advance();
        eatDigits();
    }
    if (isAlnum(peek())) {
        while (isAlnum(peek())) advance();
        Diagnostic(Phase::Lex, "E0104", Span{sp.line, sp.col, col_ - sp.col}, "invalid number literal")
            .label("a number cannot be followed by letters")
            .help("separate the number from the following name with an operator or a space")
            .raise();
    }
    const Span whole{sp.line, sp.col, col_ - sp.col};

    Token t = make(isFloat ? TokenKind::Float : TokenKind::Int, sp, digits);
    if (isFloat) {
        t.floatValue = std::strtod(digits.c_str(), nullptr);
        if (!std::isfinite(t.floatValue))
            Diagnostic(Phase::Lex, "E0105", whole, "float literal is too large")
                .label("does not fit into a 64-bit float")
                .raise();
    } else {
        auto [ptr, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), t.intValue);
        (void)ptr;
        if (ec != std::errc())
            Diagnostic(Phase::Lex, "E0105", whole, "integer literal is too large")
                .label("does not fit into `int`")
                .note("the largest `int` is 9223372036854775807")
                .help("the smallest `int` can be written as `-9223372036854775807 - 1`")
                .raise();
    }
    return t;
}

Token Lexer::identifier() {
    const Span sp = here();
    size_t start = pos_;
    while (isAlnum(peek())) advance();
    std::string text(src_.substr(start, pos_ - start));
    if (auto kw = keywordFromString(text)) return make(*kw, sp, std::move(text));
    return make(TokenKind::Ident, sp, std::move(text));
}

Token Lexer::string() {
    const Span sp = here();
    advance();  // opening quote
    std::string out;
    for (;;) {
        if (atEnd() || peek() == '\n')
            Diagnostic(Phase::Lex, "E0102", sp, "unterminated string literal")
                .label("string starts here")
                .help("add a closing `\"` before the end of the line (strings cannot span lines; use `\\n`)")
                .raise();
        char c = advance();
        if (c == '"') break;
        if (c != '\\') { out += c; continue; }

        const Span esc{line_, col_ - 1, 2};
        if (atEnd())
            Diagnostic(Phase::Lex, "E0102", sp, "unterminated string literal").label("string starts here").raise();
        char e = advance();
        switch (e) {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case '0': out += '\0'; break;
            case '\\': out += '\\'; break;
            case '"': out += '"'; break;
            default:
                Diagnostic(Phase::Lex, "E0103", esc, std::string("unknown escape sequence `\\") + e + "`")
                    .label("not a valid escape")
                    .note("valid escapes are `\\n`, `\\t`, `\\r`, `\\0`, `\\\\` and `\\\"`")
                    .raise();
        }
    }
    return make(TokenKind::String, sp, std::move(out));
}

}  // namespace garud
