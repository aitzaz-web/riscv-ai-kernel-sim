#include "pipeline_simulator.hpp"

#include <stdexcept>

PipelineSimulator::PipelineSimulator(SimConfig config)
    : config_(config), memory_(config_.l1, config_.l2, config_.dram_latency) {}

bool PipelineSimulator::is_memory_instruction(const Instruction& instr) {
    return instr.opcode == Opcode::LOAD || instr.opcode == Opcode::STORE;
}

int PipelineSimulator::execute_latency(const Instruction& instr) const {
    switch (instr.opcode) {
        case Opcode::ADD:
            return config_.add_latency;
        case Opcode::SUB:
            return config_.sub_latency;
        case Opcode::MUL:
            return config_.mul_latency;
        case Opcode::LOAD:
        case Opcode::STORE:
            return 1;
        case Opcode::BEQ:
            return config_.branch_latency;
        case Opcode::NOP:
            return config_.nop_latency;
    }
    throw std::runtime_error("unknown opcode in pipeline simulator");
}

int PipelineSimulator::start_memory_access(const Instruction& instr) {
    const uint64_t address = memory_address_for_instruction(instr);
    return memory_.access_latency(address);
}

void PipelineSimulator::begin_pending_memory(const Instruction& instr, SimStats& stats) {
    const int latency = start_memory_access(instr);
    pending_memory_.instr = instr;
    pending_memory_.valid = true;
    pending_memory_.remaining_cycles = latency;
    stats.memory_cycles += static_cast<uint64_t>(latency);
}

void PipelineSimulator::copy_memory_stats(SimStats& stats) const {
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

bool PipelineSimulator::pipeline_empty() const {
    return !fetch_.valid && !decode_.valid && !execute_.valid && !mem_stage_.valid &&
           !commit_.valid && !memory_wait_.valid && !pending_memory_.valid;
}

SimStats PipelineSimulator::run(const std::vector<Instruction>& trace) {
    SimStats stats;
    std::size_t trace_index = 0;

    while (trace_index < trace.size() || !pipeline_empty()) {
        ++stats.cycles;

        if (pending_memory_.valid && pending_memory_.remaining_cycles > 0) {
            --pending_memory_.remaining_cycles;
        }

        if (commit_.valid) {
            ++stats.instructions;
            if (is_memory_instruction(commit_.instr)) {
                ++stats.memory_instructions;
            }
            commit_.valid = false;
        }

        if (pending_memory_.valid && pending_memory_.remaining_cycles == 0) {
            ++stats.instructions;
            if (is_memory_instruction(pending_memory_.instr)) {
                ++stats.memory_instructions;
            }
            pending_memory_.valid = false;
        }

        if (memory_wait_.valid && !pending_memory_.valid && !mem_stage_.valid) {
            mem_stage_ = memory_wait_;
            memory_wait_.valid = false;
        }

        if (mem_stage_.valid) {
            if (is_memory_instruction(mem_stage_.instr)) {
                if (!pending_memory_.valid) {
                    begin_pending_memory(mem_stage_.instr, stats);
                    mem_stage_.valid = false;
                }
            } else if (!commit_.valid) {
                commit_ = mem_stage_;
                mem_stage_.valid = false;
            }
        }

        if (execute_.valid && execute_.remaining_execute_cycles == 0) {
            if (is_memory_instruction(execute_.instr)) {
                if (!mem_stage_.valid && !pending_memory_.valid && !memory_wait_.valid) {
                    mem_stage_ = execute_;
                    execute_.valid = false;
                } else if (!memory_wait_.valid) {
                    memory_wait_ = execute_;
                    execute_.valid = false;
                }
            } else if (!mem_stage_.valid) {
                mem_stage_ = execute_;
                execute_.valid = false;
            }
        }

        if (decode_.valid && !execute_.valid) {
            execute_ = decode_;
            decode_.valid = false;
            execute_.remaining_execute_cycles = execute_latency(execute_.instr);
        }

        if (fetch_.valid && !decode_.valid) {
            decode_ = fetch_;
            fetch_.valid = false;
        }

        if (!fetch_.valid && trace_index < trace.size()) {
            fetch_.instr = trace[trace_index++];
            fetch_.valid = true;
        }

        if (execute_.valid && execute_.remaining_execute_cycles > 0) {
            --execute_.remaining_execute_cycles;
            ++stats.pipeline_stall_cycles;
        } else if (execute_.valid && mem_stage_.valid) {
            ++stats.pipeline_stall_cycles;
        }

        if (memory_wait_.valid) {
            ++stats.pipeline_stall_cycles;
        }

        if (mem_stage_.valid && is_memory_instruction(mem_stage_.instr) &&
            pending_memory_.valid) {
            ++stats.pipeline_stall_cycles;
        } else if (mem_stage_.valid && !is_memory_instruction(mem_stage_.instr) &&
                   commit_.valid) {
            ++stats.pipeline_stall_cycles;
        }

    }

    copy_memory_stats(stats);
    return stats;
}
