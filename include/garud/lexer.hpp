#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "garud/error.hpp"
#include "garud/token.hpp"

namespace garud {

// Turns source text into tokens. Throws garud::Error (Phase::Lex) on the first lexical error.
class Lexer {
public:
    explicit Lexer(std::string_view source);
    std::vector<Token> tokenize();

private:
    bool atEnd() const;
    char peek(size_t ahead = 0) const;
    Span here() const;
    char advance();
    bool match(char expected);
    static Token make(TokenKind kind, Span span, std::string text);
    void skipTrivia();
    Token next();
    Token number();
    Token identifier();
    Token string();

    std::string_view src_;
    size_t pos_ = 0;
    int line_ = 1;
    int col_ = 1;
};

}  // namespace garud
