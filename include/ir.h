#pragma once
/*
 * ir.h — Three-Address Code Intermediate Representation
 *
 * WHY AN IR?
 * We don't compile directly from AST to assembly. We first lower to an IR
 * (Intermediate Representation) — a simple, machine-independent format.
 * This is exactly what LLVM IR is.
 *
 * Our IR uses THREE-ADDRESS CODE:
 *   result = operand1  op  operand2
 *
 * Every instruction has at most 3 operands. This makes optimizations easy
 * because each instruction is independent and data flow is explicit.
 *
 * Example: "int x = 2 + 3 * 4;" becomes:
 *   t0 = 3 * 4          ← temp for subexpression
 *   t1 = 2 + t0         ← temp for full expression
 *   x  = t1             ← assignment to named variable
 *
 * After constant folding optimization:
 *   x = 14              ← entire thing collapsed to one assignment
 *
 * This is EXACTLY how LLVM IR works — SSA form is an extension of 3-addr code.
 * Mentioning this connection in interviews is very powerful.
 */

#include <string>
#include <vector>
#include <variant>
#include <memory>
#include <unordered_map>
#include <optional>

// ── IR Operand ────────────────────────────────────────────────────────────────
// An operand is either a constant (42) or a named variable/temp (x, t0)
struct IROperand {
    bool        isConst;
    double      constVal;   // if isConst
    std::string name;       // if !isConst

    static IROperand makeConst(double v) {
        IROperand o; o.isConst = true; o.constVal = v; return o;
    }
    static IROperand makeVar(std::string n) {
        IROperand o; o.isConst = false; o.name = std::move(n); return o;
    }
    std::string toString() const;
};

// ── IR Instruction types ──────────────────────────────────────────────────────

enum class IROpcode {
    // Arithmetic
    ADD, SUB, MUL, DIV, MOD,
    // Comparison
    EQ, NEQ, LT, GT, LE, GE,
    // Logical
    AND, OR, NOT,
    // Data movement
    ASSIGN,     // dest = src
    // Control flow
    LABEL,      // label:
    JUMP,       // goto label
    JUMP_IF,    // if cond goto label
    JUMP_IFNOT, // if !cond goto label
    // I/O
    PRINT,
    // Function
    RETURN,
};

std::string opcodeToString(IROpcode op);

// An IR instruction: dest = left op right
// Some instructions don't use all fields (e.g., LABEL only uses dest as name)
struct IRInstr {
    IROpcode                op;
    std::string             dest;   // result variable / label name
    std::optional<IROperand> left;
    std::optional<IROperand> right;

    // Factory methods for cleaner construction
    static IRInstr makeBinary(IROpcode op, std::string dest,
                              IROperand l, IROperand r);
    static IRInstr makeAssign(std::string dest, IROperand src);
    static IRInstr makeLabel(std::string name);
    static IRInstr makeJump(std::string label);
    static IRInstr makeJumpIf(IROperand cond, std::string label);
    static IRInstr makeJumpIfNot(IROperand cond, std::string label);
    static IRInstr makePrint(IROperand val);
    static IRInstr makeReturn(IROperand val);
    static IRInstr makeUnary(IROpcode op, std::string dest, IROperand src);

    std::string toString() const;
};

// ── IR Program ────────────────────────────────────────────────────────────────
struct IRProgram {
    std::vector<IRInstr> instrs;
    void dump() const;   // print all instructions
};
