/*
 * parser.cpp — Recursive descent parser implementation
 *
 * Each parseXxx() function handles one grammar rule.
 * Functions call each other recursively — parseTerm calls parseFactor,
 * which calls parseUnary, which calls parsePrimary. This recursion
 * naturally handles nested expressions like (2 + (3 * (4 - 1))).
 */

#include "parser.h"
#include <stdexcept>
#include <sstream>

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

// ── Token navigation ──────────────────────────────────────────────────────────

const Token& Parser::current() const {
    return tokens_[pos_];
}

const Token& Parser::peek(int offset) const {
    size_t p = pos_ + offset;
    return p < tokens_.size() ? tokens_[p] : tokens_.back();
}

const Token& Parser::consume() {
    const Token& t = tokens_[pos_];
    if (pos_ + 1 < tokens_.size()) ++pos_;
    return t;
}

const Token& Parser::expect(TokenType t, const std::string& msg) {
    if (!check(t)) error(msg + " (got '" + current().value + "')");
    return consume();
}

bool Parser::check(TokenType t) const {
    return current().type == t;
}

bool Parser::match(TokenType t) {
    if (check(t)) { consume(); return true; }
    return false;
}

void Parser::error(const std::string& msg) const {
    std::ostringstream oss;
    oss << "Parse error at line " << current().line
        << ", col " << current().col << ": " << msg;
    throw std::runtime_error(oss.str());
}

// ── Program ───────────────────────────────────────────────────────────────────

Program Parser::parse() {
    Program prog;
    while (!check(TokenType::END)) {
        prog.stmts.push_back(parseStmt());
    }
    return prog;
}

// ── Statements ────────────────────────────────────────────────────────────────

std::string Parser::parseTypeName() {
    if (check(TokenType::KW_INT))   { consume(); return "int";   }
    if (check(TokenType::KW_FLOAT)) { consume(); return "float"; }
    error("expected type name");
}

std::unique_ptr<Stmt> Parser::parseStmt() {
    // Variable declarations: int x = 5; or float y;
    if (check(TokenType::KW_INT) || check(TokenType::KW_FLOAT)) {
        std::string type = parseTypeName();
        return parseVarDecl(type);
    }
    if (check(TokenType::KW_IF))     return parseIfStmt();
    if (check(TokenType::KW_WHILE))  return parseWhileStmt();
    if (check(TokenType::KW_RETURN)) return parseReturnStmt();
    if (check(TokenType::KW_PRINT))  return parsePrintStmt();
    if (check(TokenType::LBRACE))    return parseBlock();
    return parseExprStmt();
}

std::unique_ptr<Stmt> Parser::parseVarDecl(const std::string& type) {
    // int name = expr;  OR  int name;
    std::string name = expect(TokenType::IDENT, "expected variable name").value;
    std::unique_ptr<Expr> init;
    if (match(TokenType::ASSIGN)) {
        init = parseExpr();
    }
    expect(TokenType::SEMI, "expected ';' after variable declaration");
    return std::make_unique<Stmt>(VarDeclStmt(type, name, std::move(init)));
}

std::unique_ptr<Stmt> Parser::parseIfStmt() {
    consume();  // eat 'if'
    expect(TokenType::LPAREN, "expected '(' after 'if'");
    auto cond = parseExpr();
    expect(TokenType::RPAREN, "expected ')' after if condition");
    auto thenBranch = parseStmt();
    std::unique_ptr<Stmt> elseBranch;
    if (check(TokenType::KW_ELSE)) {
        consume();
        elseBranch = parseStmt();
    }
    return std::make_unique<Stmt>(
        IfStmt(std::move(cond), std::move(thenBranch), std::move(elseBranch)));
}

std::unique_ptr<Stmt> Parser::parseWhileStmt() {
    consume();  // eat 'while'
    expect(TokenType::LPAREN, "expected '(' after 'while'");
    auto cond = parseExpr();
    expect(TokenType::RPAREN, "expected ')' after while condition");
    auto body = parseStmt();
    return std::make_unique<Stmt>(WhileStmt(std::move(cond), std::move(body)));
}

std::unique_ptr<Stmt> Parser::parseReturnStmt() {
    consume();  // eat 'return'
    auto val = parseExpr();
    expect(TokenType::SEMI, "expected ';' after return");
    return std::make_unique<Stmt>(ReturnStmt(std::move(val)));
}

std::unique_ptr<Stmt> Parser::parsePrintStmt() {
    consume();  // eat 'print'
    expect(TokenType::LPAREN, "expected '(' after 'print'");
    auto val = parseExpr();
    expect(TokenType::RPAREN, "expected ')' after print argument");
    expect(TokenType::SEMI, "expected ';' after print");
    return std::make_unique<Stmt>(PrintStmt(std::move(val)));
}

std::unique_ptr<Stmt> Parser::parseBlock() {
    consume();  // eat '{'
    BlockStmt block;
    while (!check(TokenType::RBRACE) && !check(TokenType::END)) {
        block.stmts.push_back(parseStmt());
    }
    expect(TokenType::RBRACE, "expected '}' to close block");
    return std::make_unique<Stmt>(std::move(block));
}

std::unique_ptr<Stmt> Parser::parseExprStmt() {
    auto expr = parseExpr();
    expect(TokenType::SEMI, "expected ';' after expression");
    return std::make_unique<Stmt>(ExprStmt(std::move(expr)));
}

// ── Expressions (precedence climbing) ────────────────────────────────────────
//
// The call chain enforces precedence:
//   parseExpr → parseAssign → parseOr → parseAnd → parseEquality
//   → parseComparison → parseTerm → parseFactor → parseUnary → parsePrimary
//
// Lower in chain = higher precedence (binds tighter).

std::unique_ptr<Expr> Parser::parseExpr() {
    return parseAssign();
}

std::unique_ptr<Expr> Parser::parseAssign() {
    // Assignment: x = expr  (right-associative)
    // We parse the left side as a higher-precedence expr first,
    // then check if '=' follows. This handles: x = y = 5 correctly.
    auto left = parseOr();
    if (check(TokenType::ASSIGN)) {
        consume();
        // Extract name from left (must be a VarExpr)
        if (!std::holds_alternative<VarExpr>(left->node))
            throw std::runtime_error("Invalid assignment target");
        std::string name = std::get<VarExpr>(left->node).name;
        auto right = parseAssign();  // right-associative: recurse
        return std::make_unique<Expr>(AssignExpr(name, std::move(right)));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseOr() {
    auto left = parseAnd();
    while (check(TokenType::OR)) {
        std::string op = consume().value;
        auto right = parseAnd();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right)));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseAnd() {
    auto left = parseEquality();
    while (check(TokenType::AND)) {
        std::string op = consume().value;
        auto right = parseEquality();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right)));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseEquality() {
    auto left = parseComparison();
    while (check(TokenType::EQ) || check(TokenType::NEQ)) {
        std::string op = consume().value;
        auto right = parseComparison();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right)));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseComparison() {
    auto left = parseTerm();
    while (check(TokenType::LT) || check(TokenType::GT) ||
           check(TokenType::LE) || check(TokenType::GE)) {
        std::string op = consume().value;
        auto right = parseTerm();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right)));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseTerm() {
    // + and - (lower precedence than * /)
    auto left = parseFactor();
    while (check(TokenType::PLUS) || check(TokenType::MINUS)) {
        std::string op = consume().value;
        auto right = parseFactor();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right)));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseFactor() {
    // * / % (higher precedence than + -)
    auto left = parseUnary();
    while (check(TokenType::STAR) || check(TokenType::SLASH) ||
           check(TokenType::PERCENT)) {
        std::string op = consume().value;
        auto right = parseUnary();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right)));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    // -x  or  !flag
    if (check(TokenType::MINUS) || check(TokenType::NOT)) {
        std::string op = consume().value;
        auto operand = parseUnary();  // right-recursive
        return std::make_unique<Expr>(UnaryExpr(op, std::move(operand)));
    }
    return parsePrimary();
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    // Highest precedence: literals, variables, parenthesized expressions

    // Number literal
    if (check(TokenType::NUMBER)) {
        std::string val = consume().value;
        bool isFloat = val.find('.') != std::string::npos;
        return std::make_unique<Expr>(NumLitExpr(std::stod(val), isFloat));
    }

    // Variable reference
    if (check(TokenType::IDENT)) {
        std::string name = consume().value;
        return std::make_unique<Expr>(VarExpr(name));
    }

    // Parenthesized expression: ( expr )
    if (match(TokenType::LPAREN)) {
        auto expr = parseExpr();
        expect(TokenType::RPAREN, "expected ')' to close expression");
        return expr;
    }

    error("expected expression, got '" + current().value + "'");
}
