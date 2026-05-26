#pragma once

struct SimConfig {
    int add_latency = 1;
    int sub_latency = 1;
    int mul_latency = 3;
    int load_latency = 10;
    int store_latency = 10;
    int branch_latency = 1;
    int nop_latency = 1;
};

SimConfig default_sim_config();
