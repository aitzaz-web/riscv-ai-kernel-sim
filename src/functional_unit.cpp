#include "functional_unit.hpp"

#include <stdexcept>

FunctionalUnitPool::FunctionalUnitPool(FunctionalUnitConfig config) : config_(config) {
    if (config_.num_alu_units == 0 && config_.num_mul_units == 0 && config_.num_mem_units == 0) {
        throw std::runtime_error("functional unit pool must have at least one unit");
    }
}

FunctionalUnitPool::UnitKind FunctionalUnitPool::unit_kind_for(Opcode opcode) const {
    switch (opcode) {
        case Opcode::ADD:
        case Opcode::SUB:
        case Opcode::BEQ:
        case Opcode::NOP:
            return UnitKind::Alu;
        case Opcode::MUL:
            return UnitKind::Mul;
        case Opcode::LOAD:
        case Opcode::STORE:
            return UnitKind::Mem;
    }
    throw std::runtime_error("unsupported opcode for functional unit pool");
}

size_t FunctionalUnitPool::capacity_for(UnitKind kind) const {
    switch (kind) {
        case UnitKind::Alu:
            return config_.num_alu_units;
        case UnitKind::Mul:
            return config_.num_mul_units;
        case UnitKind::Mem:
            return config_.num_mem_units;
    }
    return 0;
}

const std::vector<ExecutingInstruction>& FunctionalUnitPool::busy_for(UnitKind kind) const {
    switch (kind) {
        case UnitKind::Alu:
            return busy_alu_;
        case UnitKind::Mul:
            return busy_mul_;
        case UnitKind::Mem:
            return busy_mem_;
    }
    throw std::runtime_error("invalid functional unit kind");
}

std::vector<ExecutingInstruction>& FunctionalUnitPool::busy_for(UnitKind kind) {
    switch (kind) {
        case UnitKind::Alu:
            return busy_alu_;
        case UnitKind::Mul:
            return busy_mul_;
        case UnitKind::Mem:
            return busy_mem_;
    }
    throw std::runtime_error("invalid functional unit kind");
}

bool FunctionalUnitPool::can_accept(Opcode opcode) const {
    const UnitKind kind = unit_kind_for(opcode);
    return busy_for(kind).size() < capacity_for(kind);
}

bool FunctionalUnitPool::issue(const IssueQueueEntry& entry, int latency) {
    if (latency <= 0) {
        throw std::runtime_error("functional unit latency must be > 0");
    }

    const UnitKind kind = unit_kind_for(entry.instr.opcode);
    std::vector<ExecutingInstruction>& busy = busy_for(kind);
    if (busy.size() >= capacity_for(kind)) {
        return false;
    }

    busy.push_back(ExecutingInstruction{entry, latency});
    return true;
}

std::vector<CompletedInstruction> FunctionalUnitPool::advance_units(
    std::vector<ExecutingInstruction>& busy) {
    std::vector<CompletedInstruction> completed;

    for (auto it = busy.begin(); it != busy.end();) {
        --it->remaining_cycles;
        if (it->remaining_cycles == 0) {
            CompletedInstruction done{};
            done.rob_id = it->iq_entry.rob_id;
            done.dest_phys = it->iq_entry.dest_phys;
            done.instr = it->iq_entry.instr;
            completed.push_back(done);
            it = busy.erase(it);
        } else {
            ++it;
        }
    }

    return completed;
}

std::vector<CompletedInstruction> FunctionalUnitPool::cycle() {
    std::vector<CompletedInstruction> completed;
    const auto append = [&](std::vector<CompletedInstruction> batch) {
        completed.insert(completed.end(), batch.begin(), batch.end());
    };

    append(advance_units(busy_alu_));
    append(advance_units(busy_mul_));
    append(advance_units(busy_mem_));
    return completed;
}

bool FunctionalUnitPool::empty() const {
    return busy_alu_.empty() && busy_mul_.empty() && busy_mem_.empty();
}

size_t FunctionalUnitPool::busy_count() const {
    return busy_alu_.size() + busy_mul_.size() + busy_mem_.size();
}

size_t FunctionalUnitPool::available_alu_units() const {
    return config_.num_alu_units - busy_alu_.size();
}

size_t FunctionalUnitPool::available_mul_units() const {
    return config_.num_mul_units - busy_mul_.size();
}

size_t FunctionalUnitPool::available_mem_units() const {
    return config_.num_mem_units - busy_mem_.size();
}
