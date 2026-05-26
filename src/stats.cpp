#include "stats.hpp"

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
