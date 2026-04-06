/*
 * ast.cpp — AST pretty printer for debugging
 */

#include "ast.h"
#include <iostream>

template<typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template<typename... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

static std::string indent(int n) { return std::string(n * 2, ' '); }

void printExpr(const Expr& expr, int ind) {
    std::visit(overloaded{
        [&](const NumLitExpr& e) {
            std::cout << indent(ind) << "NumLit(" << e.value << ")\n";
        },
        [&](const VarExpr& e) {
            std::cout << indent(ind) << "Var(" << e.name << ")\n";
        },
        [&](const BinaryExpr& e) {
            std::cout << indent(ind) << "Binary(" << e.op << ")\n";
            printExpr(*e.left,  ind + 1);
            printExpr(*e.right, ind + 1);
        },
        [&](const UnaryExpr& e) {
            std::cout << indent(ind) << "Unary(" << e.op << ")\n";
            printExpr(*e.operand, ind + 1);
        },
        [&](const AssignExpr& e) {
            std::cout << indent(ind) << "Assign(" << e.name << ")\n";
            printExpr(*e.value, ind + 1);
        },
    }, expr.node);
}

void printStmt(const Stmt& stmt, int ind) {
    std::visit(overloaded{
        [&](const VarDeclStmt& s) {
            std::cout << indent(ind) << "VarDecl(" << s.type << " " << s.name << ")\n";
            if (s.init) printExpr(*s.init, ind + 1);
        },
        [&](const AssignStmt& s) {
            std::cout << indent(ind) << "Assign(" << s.name << ")\n";
            printExpr(*s.value, ind + 1);
        },
        [&](const IfStmt& s) {
            std::cout << indent(ind) << "If\n";
            std::cout << indent(ind+1) << "cond:\n"; printExpr(*s.cond, ind+2);
            std::cout << indent(ind+1) << "then:\n"; printStmt(*s.thenBranch, ind+2);
            if (s.elseBranch) {
                std::cout << indent(ind+1) << "else:\n"; printStmt(*s.elseBranch, ind+2);
            }
        },
        [&](const WhileStmt& s) {
            std::cout << indent(ind) << "While\n";
            std::cout << indent(ind+1) << "cond:\n"; printExpr(*s.cond, ind+2);
            std::cout << indent(ind+1) << "body:\n"; printStmt(*s.body, ind+2);
        },
        [&](const ReturnStmt& s) {
            std::cout << indent(ind) << "Return\n";
            printExpr(*s.value, ind + 1);
        },
        [&](const PrintStmt& s) {
            std::cout << indent(ind) << "Print\n";
            printExpr(*s.value, ind + 1);
        },
        [&](const BlockStmt& s) {
            std::cout << indent(ind) << "Block\n";
            for (const auto& st : s.stmts) printStmt(*st, ind + 1);
        },
        [&](const ExprStmt& s) {
            std::cout << indent(ind) << "ExprStmt\n";
            printExpr(*s.expr, ind + 1);
        },
    }, stmt.node);
}

void printAST(const Program& prog, int ind) {
    std::cout << "=== AST ===\n";
    for (const auto& s : prog.stmts) printStmt(*s, ind);
    std::cout << "===========\n";
}
