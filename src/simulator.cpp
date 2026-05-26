#include "simulator.hpp"

#include <stdexcept>

InOrderSimulator::InOrderSimulator(SimConfig config) : config_(config) {}

int InOrderSimulator::latency_for(const Instruction& instr) const {
    switch (instr.opcode) {
        case Opcode::ADD:
            return config_.add_latency;
        case Opcode::SUB:
            return config_.sub_latency;
        case Opcode::MUL:
            return config_.mul_latency;
        case Opcode::LOAD:
            return config_.load_latency;
        case Opcode::STORE:
            return config_.store_latency;
        case Opcode::BEQ:
            return config_.branch_latency;
        case Opcode::NOP:
            return config_.nop_latency;
    }
    throw std::runtime_error("unknown opcode in simulator");
}

SimStats InOrderSimulator::run(const std::vector<Instruction>& trace) {
    SimStats stats;

    for (const Instruction& instr : trace) {
        ++stats.instructions;
        stats.cycles += static_cast<uint64_t>(latency_for(instr));
    }

    return stats;
}
