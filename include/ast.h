#pragma once
/*
 * ast.h — Abstract Syntax Tree node definitions
 *
 * WHY AN AST?
 * After lexing we have a flat list of tokens. The parser builds a TREE that
 * captures the grammatical structure and operator precedence.
 *
 * For "2 + 3 * 4":
 *        BinaryExpr(+)
 *       /             \
 *    NumLit(2)    BinaryExpr(*)
 *                 /           \
 *             NumLit(3)    NumLit(4)
 *
 * The tree shape encodes that * binds tighter than +.
 *
 * WHY std::variant + std::unique_ptr?
 * - std::unique_ptr<Node>  → tree owns its children (RAII, no leaks)
 * - std::variant<...>      → type-safe union; we know exactly what node type
 *                            we have without raw void* casts
 * - std::visit             → pattern-matching over variant types (same idea
 *                            as LLVM's dyn_cast but zero-overhead in C++17)
 */

#include <memory>
#include <variant>
#include <vector>
#include <string>
#include <optional>

// Forward declarations for recursive types
struct NumLitExpr;
struct VarExpr;
struct BinaryExpr;
struct UnaryExpr;
struct AssignExpr;
struct CallExpr;

struct VarDeclStmt;
struct AssignStmt;
struct IfStmt;
struct WhileStmt;
struct ReturnStmt;
struct PrintStmt;
struct BlockStmt;
struct ExprStmt;

// ── Expression nodes ──────────────────────────────────────────────────────────

// Number literal: 42, 3.14
struct NumLitExpr {
    double value;
    bool   isFloat;
    explicit NumLitExpr(double v, bool f = false) : value(v), isFloat(f) {}
};

// Variable reference: x, counter
struct VarExpr {
    std::string name;
    explicit VarExpr(std::string n) : name(std::move(n)) {}
};

// Binary operation: a + b, x * y, i < 10
struct BinaryExpr {
    std::string op;   // "+", "-", "*", "/", "%", "==", "!=", "<", ">", "<=", ">="
    std::unique_ptr<struct Expr> left;
    std::unique_ptr<struct Expr> right;

    BinaryExpr(std::string o,
               std::unique_ptr<struct Expr> l,
               std::unique_ptr<struct Expr> r)
        : op(std::move(o)), left(std::move(l)), right(std::move(r)) {}
};

// Unary operation: -x, !flag
struct UnaryExpr {
    std::string op;
    std::unique_ptr<struct Expr> operand;

    UnaryExpr(std::string o, std::unique_ptr<struct Expr> e)
        : op(std::move(o)), operand(std::move(e)) {}
};

// Assignment expression: x = 5 (can appear in expressions too)
struct AssignExpr {
    std::string name;
    std::unique_ptr<struct Expr> value;

    AssignExpr(std::string n, std::unique_ptr<struct Expr> v)
        : name(std::move(n)), value(std::move(v)) {}
};

// Expr = variant over all expression types
// std::variant is a type-safe tagged union — like LLVM Value* but safe
using ExprVariant = std::variant<
    NumLitExpr,
    VarExpr,
    BinaryExpr,
    UnaryExpr,
    AssignExpr
>;

struct Expr {
    ExprVariant node;
    template<typename T>
    explicit Expr(T&& n) : node(std::forward<T>(n)) {}
};

// ── Statement nodes ───────────────────────────────────────────────────────────

// Variable declaration: int x = 5;  or  int x;
struct VarDeclStmt {
    std::string type;   // "int" or "float"
    std::string name;
    std::unique_ptr<Expr> init;   // optional initializer

    VarDeclStmt(std::string t, std::string n, std::unique_ptr<Expr> i = nullptr)
        : type(std::move(t)), name(std::move(n)), init(std::move(i)) {}
};

// Assignment statement: x = expr;
struct AssignStmt {
    std::string name;
    std::unique_ptr<Expr> value;

    AssignStmt(std::string n, std::unique_ptr<Expr> v)
        : name(std::move(n)), value(std::move(v)) {}
};

// if (cond) { ... } else { ... }
struct IfStmt {
    std::unique_ptr<Expr>  cond;
    std::unique_ptr<struct Stmt> thenBranch;
    std::unique_ptr<struct Stmt> elseBranch;  // optional

    IfStmt(std::unique_ptr<Expr> c,
           std::unique_ptr<struct Stmt> t,
           std::unique_ptr<struct Stmt> e = nullptr)
        : cond(std::move(c)), thenBranch(std::move(t)), elseBranch(std::move(e)) {}
};

// while (cond) { ... }
struct WhileStmt {
    std::unique_ptr<Expr>        cond;
    std::unique_ptr<struct Stmt> body;

    WhileStmt(std::unique_ptr<Expr> c, std::unique_ptr<struct Stmt> b)
        : cond(std::move(c)), body(std::move(b)) {}
};

// return expr;
struct ReturnStmt {
    std::unique_ptr<Expr> value;
    explicit ReturnStmt(std::unique_ptr<Expr> v) : value(std::move(v)) {}
};

// print expr;
struct PrintStmt {
    std::unique_ptr<Expr> value;
    explicit PrintStmt(std::unique_ptr<Expr> v) : value(std::move(v)) {}
};

// { stmt1; stmt2; ... }
struct BlockStmt {
    std::vector<std::unique_ptr<struct Stmt>> stmts;
};

// expr;  (expression used as statement)
struct ExprStmt {
    std::unique_ptr<Expr> expr;
    explicit ExprStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) {}
};

// Stmt = variant over all statement types
using StmtVariant = std::variant<
    VarDeclStmt,
    AssignStmt,
    IfStmt,
    WhileStmt,
    ReturnStmt,
    PrintStmt,
    BlockStmt,
    ExprStmt
>;

struct Stmt {
    StmtVariant node;
    template<typename T>
    explicit Stmt(T&& n) : node(std::forward<T>(n)) {}
};

// ── Program (root of AST) ─────────────────────────────────────────────────────
struct Program {
    std::vector<std::unique_ptr<Stmt>> stmts;
};

// ── AST printer (for debugging) ───────────────────────────────────────────────
void printAST(const Program& prog, int indent = 0);
void printExpr(const Expr& expr, int indent);
void printStmt(const Stmt& stmt, int indent);
