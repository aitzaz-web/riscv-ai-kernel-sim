#include <iostream>

#include "config.hpp"
#include "instruction.hpp"
#include "simulator.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <trace_file>\n";
        return 1;
    }

    const auto trace = TraceParser::parse(argv[1]);
    InOrderSimulator simulator(default_sim_config());
    const SimStats stats = simulator.run(trace);
    stats.print(std::cout);

    return 0;
}
