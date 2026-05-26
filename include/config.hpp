#pragma once

#include "cache.hpp"

struct SimConfig {
    int add_latency = 1;
    int sub_latency = 1;
    int mul_latency = 3;
    int load_latency = 10;
    int store_latency = 10;
    int branch_latency = 1;
    int nop_latency = 1;

    CacheConfig l1{
        32 * 1024,
        64,
        4,
        4,
    };
    CacheConfig l2{
        256 * 1024,
        64,
        8,
        12,
    };
    int dram_latency = 100;

    size_t rob_size = 64;
    size_t issue_queue_size = 32;
    size_t physical_registers = 128;
    size_t dispatch_width = 2;
    size_t issue_width = 2;
    size_t commit_width = 2;
    size_t num_alu_units = 2;
    size_t num_mul_units = 1;
    size_t num_mem_units = 1;
};

SimConfig default_sim_config();
