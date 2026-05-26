#pragma once

#include <cstdint>

#include "cache.hpp"
#include "instruction.hpp"

class MemorySystem {
public:
    MemorySystem(CacheConfig l1_config, CacheConfig l2_config, int dram_latency);

    int access_latency(uint64_t address);

    uint64_t dram_accesses() const;
    const Cache& l1() const;
    const Cache& l2() const;

private:
    Cache l1_;
    Cache l2_;
    int dram_latency_;
    uint64_t dram_accesses_ = 0;
};

uint64_t base_register_address(int base_register);
uint64_t memory_address_for_instruction(const Instruction& instr);
