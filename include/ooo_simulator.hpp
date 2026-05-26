#pragma once

#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include "config.hpp"
#include "functional_unit.hpp"
#include "instruction.hpp"
#include "issue_queue.hpp"
#include "memory_system.hpp"
#include "register_renamer.hpp"
#include "rob.hpp"
#include "stats.hpp"

class OutOfOrderSimulator {
public:
    explicit OutOfOrderSimulator(SimConfig config);

    SimStats run(const std::vector<Instruction>& trace);

private:
    SimConfig config_;
    ReorderBuffer rob_;
    RegisterRenamer renamer_;
    IssueQueue issue_queue_;
    FunctionalUnitPool functional_units_;
    MemorySystem memory_system_;
    std::unordered_map<uint64_t, int> memory_latency_cache_;

    static bool is_memory_instruction(const Instruction& instr);
    static int get_arch_dest(const Instruction& instr);
    static std::pair<int, int> get_arch_sources(const Instruction& instr);
    static uint64_t compute_address(const Instruction& instr);

    int issue_latency_for(const IssueQueueEntry& entry);
    void commit_stage(SimStats& stats);
    void execute_stage(SimStats& stats);
    void issue_stage(SimStats& stats);
    void dispatch_stage(const std::vector<Instruction>& trace, std::size_t& trace_index,
                        SimStats& stats);
    void copy_memory_stats(SimStats& stats) const;
    bool simulation_done(std::size_t trace_index, std::size_t trace_size) const;
};
