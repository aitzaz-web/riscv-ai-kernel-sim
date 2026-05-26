#pragma once

#include <vector>

#include "config.hpp"
#include "instruction.hpp"
#include "memory_system.hpp"
#include "stats.hpp"

class InOrderSimulator {
public:
    explicit InOrderSimulator(SimConfig config);

    SimStats run(const std::vector<Instruction>& trace);

private:
    SimConfig config_;
    MemorySystem memory_;

    int latency_for(const Instruction& instr, uint64_t& memory_cycles_out);
    void copy_memory_stats(SimStats& stats) const;
};
