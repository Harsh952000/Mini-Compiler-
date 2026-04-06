/*
 * optimizer.cpp — Constant folding, propagation, and dead code elimination
 *
 * We run passes in a loop until no more changes occur (fixpoint iteration).
 * This is the same approach LLVM uses for its pass pipeline.
 */

#include "optimizer.h"
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <stdexcept>

// ── Helpers ───────────────────────────────────────────────────────────────────

bool Optimizer::isBinaryArith(IROpcode op) {
    return op == IROpcode::ADD || op == IROpcode::SUB ||
           op == IROpcode::MUL || op == IROpcode::DIV ||
           op == IROpcode::MOD;
}

bool Optimizer::isBinaryCompare(IROpcode op) {
    return op == IROpcode::EQ  || op == IROpcode::NEQ ||
           op == IROpcode::LT  || op == IROpcode::GT  ||
           op == IROpcode::LE  || op == IROpcode::GE;
}

double Optimizer::evalBinaryConst(IROpcode op, double l, double r) {
    switch (op) {
        case IROpcode::ADD: return l + r;
        case IROpcode::SUB: return l - r;
        case IROpcode::MUL: return l * r;
        case IROpcode::DIV:
            if (r == 0) throw std::runtime_error("Division by zero");
            return l / r;
        case IROpcode::MOD: return std::fmod(l, r);
        case IROpcode::EQ:  return l == r ? 1.0 : 0.0;
        case IROpcode::NEQ: return l != r ? 1.0 : 0.0;
        case IROpcode::LT:  return l <  r ? 1.0 : 0.0;
        case IROpcode::GT:  return l >  r ? 1.0 : 0.0;
        case IROpcode::LE:  return l <= r ? 1.0 : 0.0;
        case IROpcode::GE:  return l >= r ? 1.0 : 0.0;
        default: throw std::runtime_error("Non-constant-foldable op");
    }
}

// ── Pass 1: Constant Folding + Propagation ────────────────────────────────────
/*
 * Algorithm:
 * 1. Build a "constant map": variable → constant value (if always assigned const)
 * 2. For each instruction:
 *    a. Replace variable operands with their known constant values (propagation)
 *    b. If both operands are now constant, compute result (folding)
 *    c. Update constant map with newly computed constants
 *
 * Example trace for "int x = 2 + 3 * 4;":
 *   Before:
 *     t0 = 3 * 4          constMap: {}
 *     t1 = 2 + t0         constMap: {t0: 12}
 *     x  = t1             constMap: {t0: 12, t1: 14}
 *
 *   After propagation+folding:
 *     t0 = 12             (3*4 folded)
 *     t1 = 14             (2+12 folded after t0 propagated)
 *     x  = 14             (t1 propagated)
 *
 *   After DCE (t0, t1 never used outside):
 *     x  = 14             DONE
 */
bool Optimizer::runConstantFolding(IRProgram& prog) {
    bool changed = false;

    // ── Pre-pass: find variables assigned MORE THAN ONCE ──────────────────
    // These are NOT safe to propagate — their value changes at runtime.
    // Example: i=0 then i=i+1 in a loop → i is NOT a compile-time constant.
    std::unordered_map<std::string, int> assignCount;
    for (const auto& instr : prog.instrs) {
        if (!instr.dest.empty() &&
            instr.op != IROpcode::LABEL &&
            instr.op != IROpcode::JUMP &&
            instr.op != IROpcode::JUMP_IF &&
            instr.op != IROpcode::JUMP_IFNOT) {
            assignCount[instr.dest]++;
        }
    }

    // Only propagate variables assigned exactly once (true compile-time constants)
    std::unordered_map<std::string, double> constMap;

    for (auto& instr : prog.instrs) {
        // Step 1: Substitute known constants into operands
        auto substitute = [&](IROperand& op) {
            if (!op.isConst) {
                auto it = constMap.find(op.name);
                if (it != constMap.end()) {
                    op = IROperand::makeConst(it->second);
                    changed = true;
                }
            }
        };

        if (instr.left)  substitute(*instr.left);
        if (instr.right) substitute(*instr.right);

        // Step 2: Fold binary if both operands are now constant
        bool canFold = (isBinaryArith(instr.op) || isBinaryCompare(instr.op))
                    && instr.left  && instr.left->isConst
                    && instr.right && instr.right->isConst
                    && !instr.dest.empty();

        if (canFold) {
            double result = evalBinaryConst(
                instr.op, instr.left->constVal, instr.right->constVal);
            // Only add to constMap if this dest is assigned exactly once
            if (assignCount[instr.dest] == 1)
                constMap[instr.dest] = result;
            instr = IRInstr::makeAssign(instr.dest, IROperand::makeConst(result));
            changed = true;
        }
        // Step 3: Track single-assignment constant variables only
        else if (instr.op == IROpcode::ASSIGN
              && instr.left && instr.left->isConst
              && assignCount[instr.dest] == 1) {
            constMap[instr.dest] = instr.left->constVal;
        }
        // Multi-assigned variable — never propagate, remove from map if present
        else if (!instr.dest.empty() && instr.op != IROpcode::LABEL) {
            if (assignCount[instr.dest] > 1)
                constMap.erase(instr.dest);
        }
    }
    return changed;
}

// ── Pass 2: Dead Code Elimination ─────────────────────────────────────────────
/*
 * Algorithm:
 * 1. Scan all instructions — collect all USED variables (read operands)
 * 2. Any instruction that assigns to a temp (t0, t1, ...) that is never
 *    in the used set → remove it
 *
 * We only eliminate TEMP variables (t0, t1, ...), never user variables (x, y)
 * because user variables might be read later / have observable effects.
 *
 * This is "liveness analysis" in its simplest form — same concept as
 * LLVM's liveness analysis for register allocation.
 */
bool Optimizer::runDeadCodeElimination(IRProgram& prog) {
    // Collect all used variables
    std::unordered_set<std::string> used;
    for (const auto& instr : prog.instrs) {
        auto addUsed = [&](const std::optional<IROperand>& op) {
            if (op && !op->isConst) used.insert(op->name);
        };
        addUsed(instr.left);
        addUsed(instr.right);
        // Jump targets are "used" labels
        if (instr.op == IROpcode::JUMP ||
            instr.op == IROpcode::JUMP_IF ||
            instr.op == IROpcode::JUMP_IFNOT) {
            used.insert(instr.dest);
        }
    }

    bool changed = false;
    auto it = prog.instrs.begin();
    while (it != prog.instrs.end()) {
        // Only remove assignments to temporaries (t0, t1, ...) that are unused
        bool isAssignToTemp = (it->op != IROpcode::LABEL &&
                               it->op != IROpcode::JUMP &&
                               it->op != IROpcode::JUMP_IF &&
                               it->op != IROpcode::JUMP_IFNOT &&
                               it->op != IROpcode::PRINT &&
                               it->op != IROpcode::RETURN &&
                               !it->dest.empty() &&
                               it->dest[0] == 't' &&       // only temps
                               used.find(it->dest) == used.end());

        if (isAssignToTemp) {
            it = prog.instrs.erase(it);
            changed = true;
        } else {
            ++it;
        }
    }
    return changed;
}

// ── Main optimization pipeline ────────────────────────────────────────────────

IRProgram Optimizer::optimize(IRProgram prog) {
    // Iterate passes to fixpoint — each pass may enable more optimizations
    // e.g., constant folding creates more constants for next DCE pass
    bool changed = true;
    int  passes  = 0;
    while (changed && passes < 10) {  // cap at 10 to avoid infinite loops
        changed = false;
        changed |= runConstantFolding(prog);
        changed |= runDeadCodeElimination(prog);
        ++passes;
    }
    return prog;
}
