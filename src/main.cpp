#include <iostream>

#include "instruction.hpp"

int main() {
    std::cout << "RISC-V AI Kernel Simulator initialized.\n";

    Instruction add_instr{};
    add_instr.opcode = Opcode::ADD;
    add_instr.rd = 1;
    add_instr.rs1 = 2;
    add_instr.rs2 = 3;
    add_instr.pc = 0;

    std::cout << instruction_to_string(add_instr) << '\n';
    return 0;
}
