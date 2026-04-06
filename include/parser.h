#pragma once
/*
 * parser.h — Recursive descent parser
 *
 * WHY RECURSIVE DESCENT?
 * It's the simplest correct parser. Each grammar rule becomes one function.
 * The call stack IS the parse stack — no explicit stack needed.
 *
 * Grammar (simplified):
 *   program     → stmt*
 *   stmt        → varDecl | assignStmt | ifStmt | whileStmt
 *               | returnStmt | printStmt | block | exprStmt
 *   expr        → assign
 *   assign      → equality ( '=' assign )?
 *   equality    → comparison ( ('==' | '!=') comparison )*
 *   comparison  → term ( ('<' | '>' | '<=' | '>=') term )*
 *   term        → factor ( ('+' | '-') factor )*
 *   factor      → unary  ( ('*' | '/' | '%') unary  )*
 *   unary       → ('-' | '!') unary  |  primary
 *   primary     → NUMBER | IDENT | '(' expr ')'
 *
 * This grammar encodes operator precedence: * binds tighter than +
 * because factor() calls unary() before term() calls factor().
 */

#include "lexer.h"
#include "ast.h"
#include <vector>
#include <memory>
#include <stdexcept>

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    // Parse entire program
    Program parse();

private:
    std::vector<Token> tokens_;
    size_t             pos_ = 0;

    // Token navigation
    const Token& current() const;
    const Token& peek(int offset = 1) const;
    const Token& consume();
    const Token& expect(TokenType t, const std::string& msg);
    bool         check(TokenType t) const;
    bool         match(TokenType t);

    // Statement parsers
    std::unique_ptr<Stmt> parseStmt();
    std::unique_ptr<Stmt> parseVarDecl(const std::string& type);
    std::unique_ptr<Stmt> parseIfStmt();
    std::unique_ptr<Stmt> parseWhileStmt();
    std::unique_ptr<Stmt> parseReturnStmt();
    std::unique_ptr<Stmt> parsePrintStmt();
    std::unique_ptr<Stmt> parseBlock();
    std::unique_ptr<Stmt> parseExprStmt();

    // Expression parsers (ordered by precedence — lowest to highest)
    std::unique_ptr<Expr> parseExpr();
    std::unique_ptr<Expr> parseAssign();
    std::unique_ptr<Expr> parseOr();
    std::unique_ptr<Expr> parseAnd();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseComparison();
    std::unique_ptr<Expr> parseTerm();
    std::unique_ptr<Expr> parseFactor();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePrimary();

    std::string parseTypeName();

    [[noreturn]] void error(const std::string& msg) const;
};
