#pragma once

#include <vector>

#include "config.hpp"
#include "instruction.hpp"
#include "stats.hpp"

class InOrderSimulator {
public:
    explicit InOrderSimulator(SimConfig config);

    SimStats run(const std::vector<Instruction>& trace);

private:
    SimConfig config_;
    int latency_for(const Instruction& instr) const;
};
