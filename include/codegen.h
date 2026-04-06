#pragma once
/*
 * codegen.h — IR code generator (AST → Three-Address Code)
 *
 * Uses the VISITOR PATTERN via std::visit to walk the AST.
 * Each node type has a corresponding emit function.
 *
 * WHY VISITOR PATTERN?
 * The AST has many node types. We want to add operations
 * (codegen, type-checking, optimization) WITHOUT modifying the AST nodes.
 * std::visit(overloaded{...}, variant) is the C++17 way to do this —
 * same idea as LLVM's InstVisitor or RecursiveASTVisitor in Clang.
 */

#include "ast.h"
#include "ir.h"
#include <unordered_map>
#include <string>

class IRGenerator {
public:
    IRProgram generate(const Program& prog);

private:
    IRProgram program_;
    int       tempCounter_ = 0;
    int       labelCounter_ = 0;
    std::unordered_map<std::string, std::string> varMap_; // name → IR name

    // Fresh temp variable: t0, t1, t2, ...
    std::string newTemp();
    // Fresh label: L0, L1, L2, ...
    std::string newLabel();

    void emit(IRInstr instr);

    // Statement codegen
    void genStmt(const Stmt& stmt);
    void genVarDecl(const VarDeclStmt& s);
    void genAssignStmt(const AssignStmt& s);
    void genIfStmt(const IfStmt& s);
    void genWhileStmt(const WhileStmt& s);
    void genReturnStmt(const ReturnStmt& s);
    void genPrintStmt(const PrintStmt& s);
    void genBlock(const BlockStmt& s);

    // Expression codegen — returns the operand holding the result
    IROperand genExpr(const Expr& expr);
    IROperand genBinary(const BinaryExpr& e);
    IROperand genUnary(const UnaryExpr& e);
    IROperand genAssignExpr(const AssignExpr& e);
};
