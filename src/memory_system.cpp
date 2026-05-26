#include "memory_system.hpp"

#include "instruction.hpp"

MemorySystem::MemorySystem(CacheConfig l1_config, CacheConfig l2_config, int dram_latency)
    : l1_(l1_config), l2_(l2_config), dram_latency_(dram_latency) {}

int MemorySystem::access_latency(uint64_t address) {
    const CacheAccessResult l1_result = l1_.access(address);
    if (l1_result.hit) {
        return l1_result.latency;
    }

    const CacheAccessResult l2_result = l2_.access(address);
    if (l2_result.hit) {
        return l1_result.latency + l2_result.latency;
    }

    ++dram_accesses_;
    return l1_result.latency + l2_result.latency + dram_latency_;
}

uint64_t MemorySystem::dram_accesses() const {
    return dram_accesses_;
}

const Cache& MemorySystem::l1() const {
    return l1_;
}

const Cache& MemorySystem::l2() const {
    return l2_;
}

uint64_t base_register_address(int base_register) {
    switch (base_register) {
        case 10:
            return 0x10000000ULL;
        case 11:
            return 0x20000000ULL;
        case 12:
            return 0x30000000ULL;
        default:
            return 0x40000000ULL + static_cast<uint64_t>(base_register) * 0x100000ULL;
    }
}

uint64_t memory_address_for_instruction(const Instruction& instr) {
    if (instr.base < 0) {
        throw std::runtime_error("memory instruction missing base register");
    }
    if (instr.offset < 0) {
        throw std::runtime_error("memory instruction missing offset");
    }
    return base_register_address(instr.base) + static_cast<uint64_t>(instr.offset);
}
