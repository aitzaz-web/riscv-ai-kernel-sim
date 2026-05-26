#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum class Opcode { ADD, SUB, MUL, LOAD, STORE, BEQ, NOP };

struct Instruction {
    Opcode opcode = Opcode::NOP;
    int rd = -1;
    int rs1 = -1;
    int rs2 = -1;
    int base = -1;
    int offset = -1;
    int target = -1;
    uint64_t pc = 0;
};

std::string opcode_to_string(Opcode opcode);
int parse_register(const std::string& reg);
std::string instruction_to_string(const Instruction& instr);
Instruction parse_instruction_line(const std::string& line);
std::vector<Instruction> load_trace(const std::string& path);

class TraceParser {
public:
    static std::vector<Instruction> parse(const std::string& path);
};
