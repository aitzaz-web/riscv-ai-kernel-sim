#include "simulator.hpp"

#include <stdexcept>

InOrderSimulator::InOrderSimulator(SimConfig config)
    : config_(config), memory_(config_.l1, config_.l2, config_.dram_latency) {}

int InOrderSimulator::latency_for(const Instruction& instr, uint64_t& memory_cycles_out) {
    switch (instr.opcode) {
        case Opcode::ADD:
            return config_.add_latency;
        case Opcode::SUB:
            return config_.sub_latency;
        case Opcode::MUL:
            return config_.mul_latency;
        case Opcode::LOAD:
        case Opcode::STORE: {
            const uint64_t address = memory_address_for_instruction(instr);
            const int latency = memory_.access_latency(address);
            memory_cycles_out = static_cast<uint64_t>(latency);
            return latency;
        }
        case Opcode::BEQ:
            return config_.branch_latency;
        case Opcode::NOP:
            return config_.nop_latency;
    }
    throw std::runtime_error("unknown opcode in simulator");
}

void InOrderSimulator::copy_memory_stats(SimStats& stats) const {
    stats.l1_accesses = memory_.l1().accesses();
    stats.l1_hits = memory_.l1().hits();
    stats.l1_misses = memory_.l1().misses();
    stats.l1_hit_rate = memory_.l1().hit_rate();

    stats.l2_accesses = memory_.l2().accesses();
    stats.l2_hits = memory_.l2().hits();
    stats.l2_misses = memory_.l2().misses();
    stats.l2_hit_rate = memory_.l2().hit_rate();

    stats.dram_accesses = memory_.dram_accesses();
}

SimStats InOrderSimulator::run(const std::vector<Instruction>& trace) {
    SimStats stats;

    for (const Instruction& instr : trace) {
        ++stats.instructions;

        uint64_t mem_cycles = 0;
        const int latency = latency_for(instr, mem_cycles);
        stats.cycles += static_cast<uint64_t>(latency);

        if (instr.opcode == Opcode::LOAD || instr.opcode == Opcode::STORE) {
            ++stats.memory_instructions;
            stats.memory_cycles += mem_cycles;
        }
    }

    copy_memory_stats(stats);
    return stats;
}
