#include <cstring>
#include <iostream>
#include <string>

#include "config.hpp"
#include "instruction.hpp"
#include "ooo_simulator.hpp"
#include "pipeline_simulator.hpp"
#include "simulator.hpp"

namespace {

void print_usage(const char* program) {
    std::cerr << "Usage:\n"
              << "  " << program << " <trace_file>\n"
              << "  " << program << " --mode <inorder|pipeline|ooo> --trace <trace_file>\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string mode = "inorder";
    std::string trace_path;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--mode") == 0) {
            if (i + 1 >= argc) {
                print_usage(argv[0]);
                return 1;
            }
            mode = argv[++i];
        } else if (std::strcmp(argv[i], "--trace") == 0) {
            if (i + 1 >= argc) {
                print_usage(argv[0]);
                return 1;
            }
            trace_path = argv[++i];
        } else if (argv[i][0] == '-') {
            std::cerr << "Unknown option: " << argv[i] << '\n';
            print_usage(argv[0]);
            return 1;
        } else if (trace_path.empty()) {
            trace_path = argv[i];
        } else {
            print_usage(argv[0]);
            return 1;
        }
    }

    if (trace_path.empty()) {
        print_usage(argv[0]);
        return 1;
    }

    if (mode != "inorder" && mode != "pipeline" && mode != "ooo") {
        std::cerr << "Invalid mode: " << mode << " (expected inorder, pipeline, or ooo)\n";
        return 1;
    }

    const auto trace = TraceParser::parse(trace_path);
    const SimConfig config = default_sim_config();
    SimStats stats;

    std::cout << "Mode: " << mode << '\n';

    if (mode == "pipeline") {
        PipelineSimulator simulator(config);
        stats = simulator.run(trace);
    } else if (mode == "ooo") {
        OutOfOrderSimulator simulator(config);
        stats = simulator.run(trace);
    } else {
        InOrderSimulator simulator(config);
        stats = simulator.run(trace);
    }

    stats.print(std::cout);
    return 0;
}
