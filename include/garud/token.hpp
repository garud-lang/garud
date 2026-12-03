#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "garud/error.hpp"

namespace garud {

enum class TokenKind {
    Int, Float, String, Ident,
    KwTask, KwKeep, KwVar, KwShape, KwWhen, KwOtherwise, KwDuring, KwRepeat, KwEach, KwIn,
    KwStop, KwSkip, KwYield, KwYes, KwNo, KwAs, KwGives, KwTo, KwThrough, KwAnd, KwOr, KwNot,
    LParen, RParen, LBrace, RBrace, LBracket, RBracket,
    Comma, Colon, Semi, Dot,
    Plus, Minus, Star, Slash, Percent,
    Assign, PlusEq, MinusEq, StarEq, SlashEq, PercentEq,
    EqEq, NotEq, Lt, Le, Gt, Ge,
    Eof
};

struct Token {
    TokenKind kind = TokenKind::Eof;
    Span span;
    std::string text;  // identifier/keyword/operator text, digits of a number, decoded string contents
    int64_t intValue = 0;
    double floatValue = 0.0;
};

const char* tokenKindName(TokenKind kind);
std::optional<TokenKind> keywordFromString(std::string_view text);
std::string describeToken(const Token& token);

}  // namespace garud
