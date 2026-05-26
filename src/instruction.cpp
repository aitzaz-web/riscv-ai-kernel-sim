#include "instruction.hpp"

#include <sstream>
#include <stdexcept>

namespace {

std::string register_to_string(int reg) {
    if (reg < 0) {
        return "?";
    }
    return "x" + std::to_string(reg);
}

}  // namespace

std::string opcode_to_string(Opcode opcode) {
    switch (opcode) {
        case Opcode::ADD:
            return "ADD";
        case Opcode::SUB:
            return "SUB";
        case Opcode::MUL:
            return "MUL";
        case Opcode::LOAD:
            return "LOAD";
        case Opcode::STORE:
            return "STORE";
        case Opcode::BEQ:
            return "BEQ";
        case Opcode::NOP:
            return "NOP";
    }
    throw std::runtime_error("unknown opcode");
}

int parse_register(const std::string& reg) {
    if (reg.size() < 2 || reg[0] != 'x') {
        throw std::runtime_error("invalid register: " + reg);
    }

    int index = 0;
    for (std::size_t i = 1; i < reg.size(); ++i) {
        if (reg[i] < '0' || reg[i] > '9') {
            throw std::runtime_error("invalid register: " + reg);
        }
        index = index * 10 + (reg[i] - '0');
    }

    return index;
}

std::string instruction_to_string(const Instruction& instr) {
    std::ostringstream out;
    out << opcode_to_string(instr.opcode);

    switch (instr.opcode) {
        case Opcode::ADD:
        case Opcode::SUB:
        case Opcode::MUL:
            out << ' ' << register_to_string(instr.rd) << ' '
                << register_to_string(instr.rs1) << ' '
                << register_to_string(instr.rs2);
            break;
        case Opcode::LOAD:
            out << ' ' << register_to_string(instr.rd) << ' '
                << register_to_string(instr.base) << ' ' << instr.offset;
            break;
        case Opcode::STORE:
            out << ' ' << register_to_string(instr.rs1) << ' '
                << register_to_string(instr.base) << ' ' << instr.offset;
            break;
        case Opcode::BEQ:
            out << ' ' << register_to_string(instr.rs1) << ' '
                << register_to_string(instr.rs2) << ' ' << instr.target;
            break;
        case Opcode::NOP:
            break;
    }

    return out.str();
}
