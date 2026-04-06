/*
 * codegen.cpp — AST → Three-Address IR generation
 *
 * Key pattern: every expression returns an IROperand (either a temp or constant).
 * Statements emit instructions as side effects.
 *
 * std::visit with overloaded lambdas is used to pattern-match on AST node types.
 * This is equivalent to a virtual dispatch but zero-overhead and type-safe.
 */

#include "codegen.h"
#include <stdexcept>
#include <unordered_map>

// ── Overloaded helper for std::visit ─────────────────────────────────────────
// Combines multiple lambdas into one callable — C++17 pattern
template<typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template<typename... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

// ── Helpers ───────────────────────────────────────────────────────────────────

std::string IRGenerator::newTemp() {
    return "t" + std::to_string(tempCounter_++);
}

std::string IRGenerator::newLabel() {
    return "L" + std::to_string(labelCounter_++);
}

void IRGenerator::emit(IRInstr instr) {
    program_.instrs.push_back(std::move(instr));
}

// ── Program ───────────────────────────────────────────────────────────────────

IRProgram IRGenerator::generate(const Program& prog) {
    for (const auto& stmt : prog.stmts) genStmt(*stmt);
    return std::move(program_);
}

// ── Statements ────────────────────────────────────────────────────────────────

void IRGenerator::genStmt(const Stmt& stmt) {
    std::visit(overloaded{
        [&](const VarDeclStmt& s)  { genVarDecl(s);      },
        [&](const AssignStmt& s)   { genAssignStmt(s);    },
        [&](const IfStmt& s)       { genIfStmt(s);        },
        [&](const WhileStmt& s)    { genWhileStmt(s);     },
        [&](const ReturnStmt& s)   { genReturnStmt(s);    },
        [&](const PrintStmt& s)    { genPrintStmt(s);     },
        [&](const BlockStmt& s)    { genBlock(s);         },
        [&](const ExprStmt& s)     { genExpr(*s.expr);    },
    }, stmt.node);
}

void IRGenerator::genVarDecl(const VarDeclStmt& s) {
    varMap_[s.name] = s.name;
    if (s.init) {
        IROperand val = genExpr(*s.init);
        emit(IRInstr::makeAssign(s.name, val));
    }
}

void IRGenerator::genAssignStmt(const AssignStmt& s) {
    IROperand val = genExpr(*s.value);
    emit(IRInstr::makeAssign(s.name, val));
}

void IRGenerator::genIfStmt(const IfStmt& s) {
    /*
     * if (cond) thenBranch else elseBranch
     *
     * Generated IR:
     *   <eval cond> → t0
     *   ifnot t0 goto L_else
     *   <then code>
     *   goto L_end
     * L_else:
     *   <else code>  (if exists)
     * L_end:
     */
    std::string labelElse = newLabel();
    std::string labelEnd  = newLabel();

    IROperand cond = genExpr(*s.cond);
    emit(IRInstr::makeJumpIfNot(cond, labelElse));

    genStmt(*s.thenBranch);
    emit(IRInstr::makeJump(labelEnd));

    emit(IRInstr::makeLabel(labelElse));
    if (s.elseBranch) genStmt(*s.elseBranch);

    emit(IRInstr::makeLabel(labelEnd));
}

void IRGenerator::genWhileStmt(const WhileStmt& s) {
    /*
     * while (cond) body
     *
     * Generated IR:
     * L_cond:
     *   <eval cond> → t0
     *   ifnot t0 goto L_end
     *   <body>
     *   goto L_cond
     * L_end:
     */
    std::string labelCond = newLabel();
    std::string labelEnd  = newLabel();

    emit(IRInstr::makeLabel(labelCond));
    IROperand cond = genExpr(*s.cond);
    emit(IRInstr::makeJumpIfNot(cond, labelEnd));

    genStmt(*s.body);
    emit(IRInstr::makeJump(labelCond));

    emit(IRInstr::makeLabel(labelEnd));
}

void IRGenerator::genReturnStmt(const ReturnStmt& s) {
    IROperand val = genExpr(*s.value);
    emit(IRInstr::makeReturn(val));
}

void IRGenerator::genPrintStmt(const PrintStmt& s) {
    IROperand val = genExpr(*s.value);
    emit(IRInstr::makePrint(val));
}

void IRGenerator::genBlock(const BlockStmt& s) {
    for (const auto& stmt : s.stmts) genStmt(*stmt);
}

// ── Expressions ───────────────────────────────────────────────────────────────

IROperand IRGenerator::genExpr(const Expr& expr) {
    return std::visit(overloaded{
        [&](const NumLitExpr& e) -> IROperand {
            return IROperand::makeConst(e.value);
        },
        [&](const VarExpr& e) -> IROperand {
            return IROperand::makeVar(e.name);
        },
        [&](const BinaryExpr& e) -> IROperand {
            return genBinary(e);
        },
        [&](const UnaryExpr& e) -> IROperand {
            return genUnary(e);
        },
        [&](const AssignExpr& e) -> IROperand {
            return genAssignExpr(e);
        },
    }, expr.node);
}

// Map operator string → IROpcode
static IROpcode opToIROpcode(const std::string& op) {
    if (op == "+")  return IROpcode::ADD;
    if (op == "-")  return IROpcode::SUB;
    if (op == "*")  return IROpcode::MUL;
    if (op == "/")  return IROpcode::DIV;
    if (op == "%")  return IROpcode::MOD;
    if (op == "==") return IROpcode::EQ;
    if (op == "!=") return IROpcode::NEQ;
    if (op == "<")  return IROpcode::LT;
    if (op == ">")  return IROpcode::GT;
    if (op == "<=") return IROpcode::LE;
    if (op == ">=") return IROpcode::GE;
    if (op == "&&") return IROpcode::AND;
    if (op == "||") return IROpcode::OR;
    throw std::runtime_error("Unknown operator: " + op);
}

IROperand IRGenerator::genBinary(const BinaryExpr& e) {
    IROperand left  = genExpr(*e.left);
    IROperand right = genExpr(*e.right);
    std::string dest = newTemp();
    emit(IRInstr::makeBinary(opToIROpcode(e.op), dest, left, right));
    return IROperand::makeVar(dest);
}

IROperand IRGenerator::genUnary(const UnaryExpr& e) {
    IROperand src = genExpr(*e.operand);
    std::string dest = newTemp();
    if (e.op == "-") {
        // -x  →  t = 0 - x
        emit(IRInstr::makeBinary(IROpcode::SUB, dest,
            IROperand::makeConst(0), src));
    } else {
        emit(IRInstr::makeUnary(IROpcode::NOT, dest, src));
    }
    return IROperand::makeVar(dest);
}

IROperand IRGenerator::genAssignExpr(const AssignExpr& e) {
    IROperand val = genExpr(*e.value);
    emit(IRInstr::makeAssign(e.name, val));
    return IROperand::makeVar(e.name);
}
