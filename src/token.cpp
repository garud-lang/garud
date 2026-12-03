#include "garud/token.hpp"

#include <unordered_map>

namespace garud {

const char* tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Int: return "integer";
        case TokenKind::Float: return "float";
        case TokenKind::String: return "string";
        case TokenKind::Ident: return "identifier";
        case TokenKind::KwTask: return "`task`";
        case TokenKind::KwKeep: return "`keep`";
        case TokenKind::KwVar: return "`var`";
        case TokenKind::KwShape: return "`shape`";
        case TokenKind::KwWhen: return "`when`";
        case TokenKind::KwOtherwise: return "`otherwise`";
        case TokenKind::KwDuring: return "`during`";
        case TokenKind::KwRepeat: return "`repeat`";
        case TokenKind::KwEach: return "`each`";
        case TokenKind::KwIn: return "`in`";
        case TokenKind::KwStop: return "`stop`";
        case TokenKind::KwSkip: return "`skip`";
        case TokenKind::KwYield: return "`yield`";
        case TokenKind::KwYes: return "`yes`";
        case TokenKind::KwNo: return "`no`";
        case TokenKind::KwAs: return "`as`";
        case TokenKind::LParen: return "`(`";
        case TokenKind::RParen: return "`)`";
        case TokenKind::LBrace: return "`{`";
        case TokenKind::RBrace: return "`}`";
        case TokenKind::LBracket: return "`[`";
        case TokenKind::RBracket: return "`]`";
        case TokenKind::Comma: return "`,`";
        case TokenKind::Colon: return "`:`";
        case TokenKind::Semi: return "`;`";
        case TokenKind::Dot: return "`.`";
        case TokenKind::KwTo: return "`to`";
        case TokenKind::KwThrough: return "`through`";
        case TokenKind::KwGives: return "`gives`";
        case TokenKind::Plus: return "`+`";
        case TokenKind::Minus: return "`-`";
        case TokenKind::Star: return "`*`";
        case TokenKind::Slash: return "`/`";
        case TokenKind::Percent: return "`%`";
        case TokenKind::Assign: return "`=`";
        case TokenKind::PlusEq: return "`+=`";
        case TokenKind::MinusEq: return "`-=`";
        case TokenKind::StarEq: return "`*=`";
        case TokenKind::SlashEq: return "`/=`";
        case TokenKind::PercentEq: return "`%=`";
        case TokenKind::EqEq: return "`==`";
        case TokenKind::NotEq: return "`!=`";
        case TokenKind::Lt: return "`<`";
        case TokenKind::Le: return "`<=`";
        case TokenKind::Gt: return "`>`";
        case TokenKind::Ge: return "`>=`";
        case TokenKind::KwAnd: return "`and`";
        case TokenKind::KwOr: return "`or`";
        case TokenKind::KwNot: return "`not`";
        case TokenKind::Eof: return "end of file";
    }
    return "?";
}

std::optional<TokenKind> keywordFromString(std::string_view text) {
    static const std::unordered_map<std::string_view, TokenKind> keywords = {
        {"task", TokenKind::KwTask},       {"shape", TokenKind::KwShape},     {"keep", TokenKind::KwKeep},
        {"var", TokenKind::KwVar},         {"when", TokenKind::KwWhen},       {"otherwise", TokenKind::KwOtherwise},
        {"during", TokenKind::KwDuring},   {"repeat", TokenKind::KwRepeat},   {"each", TokenKind::KwEach},
        {"in", TokenKind::KwIn},           {"stop", TokenKind::KwStop},       {"skip", TokenKind::KwSkip},
        {"yield", TokenKind::KwYield},     {"yes", TokenKind::KwYes},         {"no", TokenKind::KwNo},
        {"as", TokenKind::KwAs},           {"gives", TokenKind::KwGives},     {"to", TokenKind::KwTo},
        {"through", TokenKind::KwThrough}, {"and", TokenKind::KwAnd},         {"or", TokenKind::KwOr},
        {"not", TokenKind::KwNot},
    };
    auto it = keywords.find(text);
    if (it == keywords.end()) return std::nullopt;
    return it->second;
}

std::string describeToken(const Token& token) {
    switch (token.kind) {
        case TokenKind::Eof: return "end of file";
        case TokenKind::String: return "a string literal";
        default: return "`" + token.text + "`";
    }
}

}  // namespace garud
