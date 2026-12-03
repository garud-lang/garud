#pragma once

#include <string>
#include <vector>

#include "garud/ast.hpp"
#include "garud/token.hpp"

namespace garud {

// Recursive-descent parser. Throws garud::Error (Phase::Parse) on the first syntax error.
//
//   program   := (task | shape)*
//   task      := "task" IDENT "(" params? ")" ("gives" type)? block
//   shape     := "shape" IDENT "{" (IDENT ":" type ","?)* "}"
//   statement := keep | var | when | during | repeat | each | stop | skip | yield | assign | call
//   expr      := or  <  and  <  comparison  <  + -  <  * / %  <  as  <  unary  <  postfix
class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    Program parseProgram();

private:
    // token helpers
    const Token& peek(size_t ahead = 0) const;
    const Token& previous() const;
    const Token& advance();
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    const Token& expect(TokenKind kind, const std::string& context = "");
    void expectSemicolon();
    std::string expectIdentifier(const char* what, Span* span = nullptr);
    Span endOfPrevious() const;
    [[noreturn]] void errorExpected(const std::string& what, const std::string& label = {}) const;

    // declarations
    std::unique_ptr<FnDecl> parseFn();
    std::unique_ptr<StructDecl> parseStruct();
    TypePtr parseType(Span* span = nullptr);

    // statements
    Block parseBlock();
    StmtPtr parseStatement();
    StmtPtr parseLet();
    StmtPtr parseIf();
    StmtPtr parseWhile();
    StmtPtr parseLoop();
    StmtPtr parseFor();
    StmtPtr parseReturn();
    StmtPtr parseSimpleStatement();

    // expressions
    ExprPtr parseExpr();
    ExprPtr parseOr();
    ExprPtr parseAnd();
    ExprPtr parseComparison();
    ExprPtr parseAdditive();
    ExprPtr parseMultiplicative();
    ExprPtr parseCast();
    ExprPtr parseUnary();
    ExprPtr parsePostfix();
    ExprPtr parsePrimary();
    ExprPtr parseStructLiteral();
    ExprPtr parseCondition();

    std::vector<Token> tokens_;
    size_t pos_ = 0;
    bool noStructLiteral_ = false;  // true while parsing `when`/`during`/`each` headers
    int depth_ = 0;                 // current nesting depth, to reject absurd input
};

}  // namespace garud
