#pragma once

#include <vector>

#include "config.hpp"
#include "instruction.hpp"
#include "memory_system.hpp"
#include "stats.hpp"

class PipelineSimulator {
public:
    explicit PipelineSimulator(SimConfig config);

    SimStats run(const std::vector<Instruction>& trace);

private:
    struct PipelineSlot {
        bool valid = false;
        Instruction instr{};
        int remaining_execute_cycles = 0;
    };

    struct PendingMemorySlot {
        bool valid = false;
        Instruction instr{};
        int remaining_cycles = 0;
    };

    SimConfig config_;
    MemorySystem memory_;

    PipelineSlot fetch_;
    PipelineSlot decode_;
    PipelineSlot execute_;
    PipelineSlot mem_stage_;
    PipelineSlot commit_;
    PipelineSlot memory_wait_;
    PendingMemorySlot pending_memory_;

    static bool is_memory_instruction(const Instruction& instr);
    int execute_latency(const Instruction& instr) const;
    int start_memory_access(const Instruction& instr);
    void begin_pending_memory(const Instruction& instr, SimStats& stats);
    void copy_memory_stats(SimStats& stats) const;
    bool pipeline_empty() const;
};
