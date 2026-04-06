#pragma once
/*
 * optimizer.h — IR Optimizer
 *
 * Implements two classic compiler optimizations:
 *
 * 1. CONSTANT FOLDING
 *    If both operands of an instruction are constants, compute at compile time.
 *    "t0 = 3 * 4"  →  "t0 = 12"
 *    This is the most common optimization in every real compiler.
 *    LLVM does this in ConstantFoldInstruction().
 *
 * 2. CONSTANT PROPAGATION
 *    If a variable is always assigned a constant, replace its uses.
 *    "x = 5; t0 = x + 3"  →  "x = 5; t0 = 5 + 3"  →  "x = 5; t0 = 8"
 *
 * 3. DEAD CODE ELIMINATION (DCE)
 *    Remove assignments to variables that are never used.
 *    "t0 = 3 * 4"  (if t0 never read) → deleted
 *    LLVM calls this "Dead Instruction Elimination".
 *
 * WHY OPTIMIZE ON IR, NOT AST?
 * IR is flat and uniform — every instruction has the same shape.
 * AST is nested and heterogeneous — harder to scan for patterns.
 * This is why every real compiler (GCC, LLVM, MSVC) optimizes on IR.
 */

#include "ir.h"

class Optimizer {
public:
    // Run all optimization passes — returns optimized IR
    IRProgram optimize(IRProgram prog);

private:
    // Pass 1: Constant folding + constant propagation
    // Returns true if any change was made (so we can iterate to fixpoint)
    bool runConstantFolding(IRProgram& prog);

    // Pass 2: Dead code elimination
    bool runDeadCodeElimination(IRProgram& prog);

    // Helper: evaluate a binary operation on two constants
    static double evalBinaryConst(IROpcode op, double l, double r);
    static bool   isBinaryArith(IROpcode op);
    static bool   isBinaryCompare(IROpcode op);
};
