#include "instruction.hpp"

#include <fstream>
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

namespace {

std::string trim(const std::string& line) {
    const auto start = line.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const auto end = line.find_last_not_of(" \t\r\n");
    return line.substr(start, end - start + 1);
}

bool is_skippable_line(const std::string& line) {
    const std::string trimmed = trim(line);
    return trimmed.empty() || trimmed[0] == '#';
}

}  // namespace

Instruction parse_instruction_line(const std::string& line) {
    const std::string trimmed = trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
        throw std::runtime_error("cannot parse empty or comment line");
    }

    std::istringstream iss(trimmed);
    std::string op;
    iss >> op;

    Instruction instr{};

    if (op == "ADD") {
        instr.opcode = Opcode::ADD;
        std::string rd, rs1, rs2;
        iss >> rd >> rs1 >> rs2;
        instr.rd = parse_register(rd);
        instr.rs1 = parse_register(rs1);
        instr.rs2 = parse_register(rs2);
    } else if (op == "SUB") {
        instr.opcode = Opcode::SUB;
        std::string rd, rs1, rs2;
        iss >> rd >> rs1 >> rs2;
        instr.rd = parse_register(rd);
        instr.rs1 = parse_register(rs1);
        instr.rs2 = parse_register(rs2);
    } else if (op == "MUL") {
        instr.opcode = Opcode::MUL;
        std::string rd, rs1, rs2;
        iss >> rd >> rs1 >> rs2;
        instr.rd = parse_register(rd);
        instr.rs1 = parse_register(rs1);
        instr.rs2 = parse_register(rs2);
    } else if (op == "LOAD") {
        instr.opcode = Opcode::LOAD;
        std::string rd, base;
        iss >> rd >> base >> instr.offset;
        instr.rd = parse_register(rd);
        instr.base = parse_register(base);
    } else if (op == "STORE") {
        instr.opcode = Opcode::STORE;
        std::string rs, base;
        iss >> rs >> base >> instr.offset;
        instr.rs1 = parse_register(rs);
        instr.base = parse_register(base);
    } else if (op == "BEQ") {
        instr.opcode = Opcode::BEQ;
        std::string rs1, rs2;
        iss >> rs1 >> rs2 >> instr.target;
        instr.rs1 = parse_register(rs1);
        instr.rs2 = parse_register(rs2);
    } else if (op == "NOP") {
        instr.opcode = Opcode::NOP;
    } else {
        throw std::runtime_error("unknown opcode: " + op);
    }

    if (iss.fail()) {
        throw std::runtime_error("malformed instruction line: " + trimmed);
    }

    return instr;
}

std::vector<Instruction> load_trace(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("failed to open trace file: " + path);
    }

    std::vector<Instruction> trace;
    std::string line;
    uint64_t pc = 0;

    while (std::getline(file, line)) {
        if (is_skippable_line(line)) {
            continue;
        }

        Instruction instr = parse_instruction_line(line);
        instr.pc = pc;
        trace.push_back(instr);
        ++pc;
    }

    return trace;
}

std::vector<Instruction> TraceParser::parse(const std::string& path) {
    return load_trace(path);
}
