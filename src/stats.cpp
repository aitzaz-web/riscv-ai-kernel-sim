#include "stats.hpp"

#include "config.hpp"

#include <iomanip>

double SimStats::ipc() const {
    if (cycles == 0) {
        return 0.0;
    }
    return static_cast<double>(instructions) / static_cast<double>(cycles);
}

void SimStats::print(std::ostream& os) const {
    os << std::fixed << std::setprecision(3);
    os << "Instructions: " << instructions << '\n';
    os << "Cycles: " << cycles << '\n';
    os << "IPC: " << ipc() << '\n';
    os << "Memory instructions: " << memory_instructions << '\n';
    os << "Memory cycles: " << memory_cycles << '\n';
    os << "L1 accesses: " << l1_accesses << '\n';
    os << "L1 hits: " << l1_hits << '\n';
    os << "L1 misses: " << l1_misses << '\n';
    os << "L1 hit rate: " << l1_hit_rate << '\n';
    os << "L2 accesses: " << l2_accesses << '\n';
    os << "L2 hits: " << l2_hits << '\n';
    os << "L2 misses: " << l2_misses << '\n';
    os << "L2 hit rate: " << l2_hit_rate << '\n';
    os << "DRAM accesses: " << dram_accesses << '\n';
    if (pipeline_stall_cycles > 0) {
        os << "Pipeline stall cycles: " << pipeline_stall_cycles << '\n';
    }
    os << "ROB full stalls: " << rob_full_stalls << '\n';
    os << "IQ full stalls: " << iq_full_stalls << '\n';
    os << "Phys reg stalls: " << phys_reg_stalls << '\n';
    os << "Dispatch stalls: " << dispatch_stalls << '\n';
    os << "Issued instructions: " << issued_instructions << '\n';
    os << "Completed instructions: " << completed_instructions << '\n';
    os << "Commit stalls: " << commit_stalls << '\n';
}

void SimStats::print_csv_header(std::ostream& os) const {
    os << "mode,trace,instructions,cycles,ipc,l1_accesses,l1_hits,l1_misses,l1_hit_rate,"
          "l2_accesses,l2_hits,l2_misses,l2_hit_rate,dram_accesses,memory_instructions,"
          "memory_cycles,rob_full_stalls,iq_full_stalls,phys_reg_stalls,dispatch_stalls,"
          "issued_instructions,completed_instructions,commit_stalls,rob_size,issue_queue_"
          "size,physical_registers,dispatch_width,issue_width,commit_width,l1_size,l2_size,"
          "dram_latency\n";
}

void SimStats::print_csv_row(std::ostream& os, const std::string& mode, const std::string& trace,
                             const SimConfig& config) const {
    os << std::fixed << std::setprecision(6);
    os << mode << ',' << trace << ',' << instructions << ',' << cycles << ',' << ipc() << ','
       << l1_accesses << ',' << l1_hits << ',' << l1_misses << ',' << l1_hit_rate << ','
       << l2_accesses << ',' << l2_hits << ',' << l2_misses << ',' << l2_hit_rate << ','
       << dram_accesses << ',' << memory_instructions << ',' << memory_cycles << ','
       << rob_full_stalls << ',' << iq_full_stalls << ',' << phys_reg_stalls << ','
       << dispatch_stalls << ',' << issued_instructions << ',' << completed_instructions
       << ',' << commit_stalls << ',' << config.rob_size << ',' << config.issue_queue_size
       << ',' << config.physical_registers << ',' << config.dispatch_width << ','
       << config.issue_width << ',' << config.commit_width << ',' << config.l1.size_bytes
       << ',' << config.l2.size_bytes << ',' << config.dram_latency << '\n';
}
