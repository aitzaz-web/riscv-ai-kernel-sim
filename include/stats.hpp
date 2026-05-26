#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>

struct SimConfig;

struct SimStats {
    uint64_t instructions = 0;
    uint64_t cycles = 0;

    uint64_t l1_accesses = 0;
    uint64_t l1_hits = 0;
    uint64_t l1_misses = 0;
    double l1_hit_rate = 0.0;

    uint64_t l2_accesses = 0;
    uint64_t l2_hits = 0;
    uint64_t l2_misses = 0;
    double l2_hit_rate = 0.0;

    uint64_t dram_accesses = 0;
    uint64_t memory_instructions = 0;
    uint64_t memory_cycles = 0;
    uint64_t pipeline_stall_cycles = 0;

    uint64_t rob_full_stalls = 0;
    uint64_t iq_full_stalls = 0;
    uint64_t phys_reg_stalls = 0;
    uint64_t dispatch_stalls = 0;
    uint64_t issued_instructions = 0;
    uint64_t completed_instructions = 0;
    uint64_t commit_stalls = 0;

    double ipc() const;
    void print(std::ostream& os) const;
    void print_csv_header(std::ostream& os) const;
    void print_csv_row(std::ostream& os, const std::string& mode, const std::string& trace,
                        const SimConfig& config) const;
};
