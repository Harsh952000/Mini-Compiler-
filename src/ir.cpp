/*
 * ir.cpp — IR instruction implementation
 */

#include "ir.h"
#include <sstream>
#include <iostream>

std::string IROperand::toString() const {
    if (isConst) {
        // Print as integer if whole number
        if (constVal == (long long)constVal)
            return std::to_string((long long)constVal);
        return std::to_string(constVal);
    }
    return name;
}

std::string opcodeToString(IROpcode op) {
    switch (op) {
        case IROpcode::ADD:        return "+";
        case IROpcode::SUB:        return "-";
        case IROpcode::MUL:        return "*";
        case IROpcode::DIV:        return "/";
        case IROpcode::MOD:        return "%";
        case IROpcode::EQ:         return "==";
        case IROpcode::NEQ:        return "!=";
        case IROpcode::LT:         return "<";
        case IROpcode::GT:         return ">";
        case IROpcode::LE:         return "<=";
        case IROpcode::GE:         return ">=";
        case IROpcode::AND:        return "&&";
        case IROpcode::OR:         return "||";
        case IROpcode::NOT:        return "!";
        case IROpcode::ASSIGN:     return "=";
        case IROpcode::LABEL:      return "LABEL";
        case IROpcode::JUMP:       return "JUMP";
        case IROpcode::JUMP_IF:    return "JUMP_IF";
        case IROpcode::JUMP_IFNOT: return "JUMP_IFNOT";
        case IROpcode::PRINT:      return "PRINT";
        case IROpcode::RETURN:     return "RETURN";
    }
    return "?";
}

// ── Factory methods ───────────────────────────────────────────────────────────

IRInstr IRInstr::makeBinary(IROpcode op, std::string dest,
                             IROperand l, IROperand r) {
    IRInstr i; i.op = op; i.dest = std::move(dest);
    i.left = l; i.right = r; return i;
}
IRInstr IRInstr::makeAssign(std::string dest, IROperand src) {
    IRInstr i; i.op = IROpcode::ASSIGN; i.dest = std::move(dest);
    i.left = src; return i;
}
IRInstr IRInstr::makeLabel(std::string name) {
    IRInstr i; i.op = IROpcode::LABEL; i.dest = std::move(name); return i;
}
IRInstr IRInstr::makeJump(std::string label) {
    IRInstr i; i.op = IROpcode::JUMP; i.dest = std::move(label); return i;
}
IRInstr IRInstr::makeJumpIf(IROperand cond, std::string label) {
    IRInstr i; i.op = IROpcode::JUMP_IF; i.dest = std::move(label);
    i.left = cond; return i;
}
IRInstr IRInstr::makeJumpIfNot(IROperand cond, std::string label) {
    IRInstr i; i.op = IROpcode::JUMP_IFNOT; i.dest = std::move(label);
    i.left = cond; return i;
}
IRInstr IRInstr::makePrint(IROperand val) {
    IRInstr i; i.op = IROpcode::PRINT; i.left = val; return i;
}
IRInstr IRInstr::makeReturn(IROperand val) {
    IRInstr i; i.op = IROpcode::RETURN; i.left = val; return i;
}
IRInstr IRInstr::makeUnary(IROpcode op, std::string dest, IROperand src) {
    IRInstr i; i.op = op; i.dest = std::move(dest); i.left = src; return i;
}

// ── toString ──────────────────────────────────────────────────────────────────

std::string IRInstr::toString() const {
    std::ostringstream oss;
    switch (op) {
        case IROpcode::LABEL:
            oss << dest << ":";
            break;
        case IROpcode::JUMP:
            oss << "  goto " << dest;
            break;
        case IROpcode::JUMP_IF:
            oss << "  if " << left->toString() << " goto " << dest;
            break;
        case IROpcode::JUMP_IFNOT:
            oss << "  ifnot " << left->toString() << " goto " << dest;
            break;
        case IROpcode::PRINT:
            oss << "  print " << left->toString();
            break;
        case IROpcode::RETURN:
            oss << "  return " << left->toString();
            break;
        case IROpcode::ASSIGN:
            oss << "  " << dest << " = " << left->toString();
            break;
        case IROpcode::NOT:
            oss << "  " << dest << " = !" << left->toString();
            break;
        default:
            // Binary: dest = left op right
            oss << "  " << dest << " = "
                << left->toString()
                << " " << opcodeToString(op) << " "
                << right->toString();
            break;
    }
    return oss.str();
}

void IRProgram::dump() const {
    std::cout << "=== IR Dump ===\n";
    for (const auto& instr : instrs)
        std::cout << instr.toString() << "\n";
    std::cout << "===============\n";
}
