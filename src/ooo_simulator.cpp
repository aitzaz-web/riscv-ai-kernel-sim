#include "ooo_simulator.hpp"

#include <stdexcept>

OutOfOrderSimulator::OutOfOrderSimulator(SimConfig config)
    : config_(config),
      rob_(config_.rob_size),
      renamer_(config_.physical_registers),
      issue_queue_(config_.issue_queue_size),
      functional_units_(FunctionalUnitConfig{config_.num_alu_units, config_.num_mul_units,
                                             config_.num_mem_units}),
      memory_system_(config_.l1, config_.l2, config_.dram_latency) {}

bool OutOfOrderSimulator::is_memory_instruction(const Instruction& instr) {
    return instr.opcode == Opcode::LOAD || instr.opcode == Opcode::STORE;
}

int OutOfOrderSimulator::get_arch_dest(const Instruction& instr) {
    switch (instr.opcode) {
        case Opcode::ADD:
        case Opcode::SUB:
        case Opcode::MUL:
        case Opcode::LOAD:
            return instr.rd;
        case Opcode::STORE:
        case Opcode::BEQ:
        case Opcode::NOP:
            return -1;
    }
    throw std::runtime_error("unknown opcode in out-of-order simulator");
}

std::pair<int, int> OutOfOrderSimulator::get_arch_sources(const Instruction& instr) {
    switch (instr.opcode) {
        case Opcode::ADD:
        case Opcode::SUB:
        case Opcode::MUL:
        case Opcode::BEQ:
            return {instr.rs1, instr.rs2};
        case Opcode::LOAD:
            return {instr.base, -1};
        case Opcode::STORE:
            return {instr.rs1, instr.base};
        case Opcode::NOP:
            return {-1, -1};
    }
    throw std::runtime_error("unknown opcode in out-of-order simulator");
}

uint64_t OutOfOrderSimulator::compute_address(const Instruction& instr) {
    return memory_address_for_instruction(instr);
}

int OutOfOrderSimulator::issue_latency_for(const IssueQueueEntry& entry) {
    if (is_memory_instruction(entry.instr)) {
        const auto cached = memory_latency_cache_.find(entry.rob_id);
        if (cached != memory_latency_cache_.end()) {
            return cached->second;
        }

        const int latency = memory_system_.access_latency(compute_address(entry.instr));
        memory_latency_cache_[entry.rob_id] = latency;
        return latency;
    }

    switch (entry.instr.opcode) {
        case Opcode::ADD:
            return config_.add_latency;
        case Opcode::SUB:
            return config_.sub_latency;
        case Opcode::MUL:
            return config_.mul_latency;
        case Opcode::BEQ:
            return config_.branch_latency;
        case Opcode::NOP:
            return config_.nop_latency;
        case Opcode::LOAD:
        case Opcode::STORE:
            break;
    }
    throw std::runtime_error("unknown opcode in out-of-order simulator");
}

void OutOfOrderSimulator::commit_stage(SimStats& stats) {
    size_t committed = 0;
    while (committed < config_.commit_width && rob_.can_commit()) {
        const ROBEntry entry = rob_.commit_head();
        if (entry.old_phys_dest >= static_cast<int>(RegisterRenamer::kNumArchRegisters)) {
            renamer_.free_phys(entry.old_phys_dest);
        }

        ++stats.instructions;
        if (is_memory_instruction(entry.instr)) {
            ++stats.memory_instructions;
        }
        ++committed;
    }

    if (committed == 0 && !rob_.empty()) {
        ++stats.commit_stalls;
    }
}

void OutOfOrderSimulator::execute_stage(SimStats& stats) {
    const std::vector<CompletedInstruction> completed = functional_units_.cycle();
    for (const CompletedInstruction& done : completed) {
        rob_.mark_completed(done.rob_id);
        rob_.mark_ready(done.rob_id);

        if (done.dest_phys != -1) {
            renamer_.mark_ready(done.dest_phys);
            issue_queue_.wakeup(done.dest_phys);
        }

        ++stats.completed_instructions;
    }
}

void OutOfOrderSimulator::issue_stage(SimStats& stats) {
    const std::vector<IssueQueueEntry> selected =
        issue_queue_.select_ready(config_.issue_width);

    std::vector<IssueQueueEntry> deferred;
    deferred.reserve(selected.size());

    for (const IssueQueueEntry& entry : selected) {
        if (!functional_units_.can_accept(entry.instr.opcode)) {
            deferred.push_back(entry);
            continue;
        }

        const int latency = issue_latency_for(entry);
        if (functional_units_.issue(entry, latency)) {
            ++stats.issued_instructions;
            if (is_memory_instruction(entry.instr)) {
                stats.memory_cycles += static_cast<uint64_t>(latency);
            }
        } else {
            deferred.push_back(entry);
        }
    }

    for (const IssueQueueEntry& entry : deferred) {
        issue_queue_.reinsert(entry);
    }
}

void OutOfOrderSimulator::dispatch_stage(const std::vector<Instruction>& trace,
                                         std::size_t& trace_index, SimStats& stats) {
    size_t dispatched = 0;

    while (dispatched < config_.dispatch_width && trace_index < trace.size()) {
        if (rob_.full()) {
            ++stats.rob_full_stalls;
            ++stats.dispatch_stalls;
            break;
        }

        if (issue_queue_.full()) {
            ++stats.iq_full_stalls;
            ++stats.dispatch_stalls;
            break;
        }

        const Instruction& instr = trace[trace_index];
        const int arch_dest = get_arch_dest(instr);

        if (arch_dest > 0 && !renamer_.has_free_phys()) {
            ++stats.phys_reg_stalls;
            ++stats.dispatch_stalls;
            break;
        }

        const auto [src1_arch, src2_arch] = get_arch_sources(instr);

        int src1_phys = -1;
        int src2_phys = -1;
        bool src1_ready = true;
        bool src2_ready = true;

        if (src1_arch >= 0) {
            src1_phys = renamer_.get_phys(src1_arch);
            src1_ready = renamer_.is_ready(src1_phys);
        }
        if (src2_arch >= 0) {
            src2_phys = renamer_.get_phys(src2_arch);
            src2_ready = renamer_.is_ready(src2_phys);
        }

        const RenameResult rename = renamer_.rename_destination(arch_dest);

        ROBEntry rob_entry{};
        rob_entry.instr = instr;
        rob_entry.arch_dest = arch_dest;
        rob_entry.phys_dest = rename.new_phys;
        rob_entry.old_phys_dest = rename.old_phys;
        const uint64_t rob_id = rob_.allocate(rob_entry);

        IssueQueueEntry iq_entry{};
        iq_entry.rob_id = rob_id;
        iq_entry.instr = instr;
        iq_entry.src1_phys = src1_phys;
        iq_entry.src2_phys = src2_phys;
        iq_entry.src1_ready = src1_ready;
        iq_entry.src2_ready = src2_ready;
        iq_entry.dest_phys = rename.new_phys;
        issue_queue_.insert(iq_entry);

        ++trace_index;
        ++dispatched;
    }
}

void OutOfOrderSimulator::copy_memory_stats(SimStats& stats) const {
    stats.l1_accesses = memory_system_.l1().accesses();
    stats.l1_hits = memory_system_.l1().hits();
    stats.l1_misses = memory_system_.l1().misses();
    stats.l1_hit_rate = memory_system_.l1().hit_rate();

    stats.l2_accesses = memory_system_.l2().accesses();
    stats.l2_hits = memory_system_.l2().hits();
    stats.l2_misses = memory_system_.l2().misses();
    stats.l2_hit_rate = memory_system_.l2().hit_rate();

    stats.dram_accesses = memory_system_.dram_accesses();
}

bool OutOfOrderSimulator::simulation_done(std::size_t trace_index,
                                          std::size_t trace_size) const {
    return trace_index >= trace_size && rob_.empty() && issue_queue_.empty() &&
           functional_units_.empty();
}

SimStats OutOfOrderSimulator::run(const std::vector<Instruction>& trace) {
    SimStats stats;
    std::size_t trace_index = 0;

    while (!simulation_done(trace_index, trace.size())) {
        ++stats.cycles;
        commit_stage(stats);
        execute_stage(stats);
        issue_stage(stats);
        dispatch_stage(trace, trace_index, stats);
    }

    copy_memory_stats(stats);
    return stats;
}
