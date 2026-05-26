#pragma once

#include <cstddef>
#include <vector>

#include "instruction.hpp"
#include "issue_queue.hpp"

struct ExecutingInstruction {
    IssueQueueEntry iq_entry{};
    int remaining_cycles = 0;
};

struct CompletedInstruction {
    uint64_t rob_id = 0;
    int dest_phys = -1;
    Instruction instr{};
};

struct FunctionalUnitConfig {
    size_t num_alu_units = 2;
    size_t num_mul_units = 1;
    size_t num_mem_units = 1;
};

class FunctionalUnitPool {
public:
    explicit FunctionalUnitPool(FunctionalUnitConfig config);

    bool can_accept(Opcode opcode) const;
    bool issue(const IssueQueueEntry& entry, int latency);
    std::vector<CompletedInstruction> cycle();

    bool empty() const;
    size_t busy_count() const;
    size_t available_alu_units() const;
    size_t available_mul_units() const;
    size_t available_mem_units() const;

private:
    enum class UnitKind { Alu, Mul, Mem };

    FunctionalUnitConfig config_;
    std::vector<ExecutingInstruction> busy_alu_;
    std::vector<ExecutingInstruction> busy_mul_;
    std::vector<ExecutingInstruction> busy_mem_;

    UnitKind unit_kind_for(Opcode opcode) const;
    size_t capacity_for(UnitKind kind) const;
    const std::vector<ExecutingInstruction>& busy_for(UnitKind kind) const;
    std::vector<ExecutingInstruction>& busy_for(UnitKind kind);
    std::vector<CompletedInstruction> advance_units(std::vector<ExecutingInstruction>& busy);
};
