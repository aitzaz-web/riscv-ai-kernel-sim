#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

#include "config.hpp"
#include "instruction.hpp"
#include "ooo_simulator.hpp"
#include "pipeline_simulator.hpp"
#include "simulator.hpp"

namespace {

struct CliOptions {
    std::string mode = "inorder";
    std::string trace_path;
    bool csv_output = false;
    SimConfig config = default_sim_config();
};

void print_usage(const char* program) {
    std::cerr
        << "Usage:\n"
        << "  " << program << " <trace_file>\n"
        << "  " << program << " --mode <inorder|pipeline|ooo> --trace <trace_file> [options]\n"
        << "\nOptions:\n"
        << "  --rob-size <int>\n"
        << "  --issue-queue-size <int>\n"
        << "  --physical-registers <int>\n"
        << "  --dispatch-width <int>\n"
        << "  --issue-width <int>\n"
        << "  --commit-width <int>\n"
        << "  --l1-size <bytes>\n"
        << "  --l2-size <bytes>\n"
        << "  --l1-assoc <int>\n"
        << "  --l2-assoc <int>\n"
        << "  --dram-latency <int>\n"
        << "  --csv\n";
}

bool parse_size_t_arg(const char* value, size_t& out) {
    try {
        const long long parsed = std::stoll(value);
        if (parsed < 0) {
            return false;
        }
        out = static_cast<size_t>(parsed);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parse_int_arg(const char* value, int& out) {
    try {
        const long long parsed = std::stoll(value);
        out = static_cast<int>(parsed);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool require_value(int& index, int argc, char* argv[], const char* flag) {
    if (index + 1 >= argc) {
        std::cerr << "Missing value for " << flag << '\n';
        return false;
    }
    ++index;
    return true;
}

bool parse_options(int argc, char* argv[], CliOptions& options) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--mode") == 0) {
            if (!require_value(i, argc, argv, "--mode")) {
                return false;
            }
            options.mode = argv[i];
        } else if (std::strcmp(argv[i], "--trace") == 0) {
            if (!require_value(i, argc, argv, "--trace")) {
                return false;
            }
            options.trace_path = argv[i];
        } else if (std::strcmp(argv[i], "--rob-size") == 0) {
            if (!require_value(i, argc, argv, "--rob-size")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.rob_size)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--issue-queue-size") == 0) {
            if (!require_value(i, argc, argv, "--issue-queue-size")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.issue_queue_size)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--physical-registers") == 0) {
            if (!require_value(i, argc, argv, "--physical-registers")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.physical_registers)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--dispatch-width") == 0) {
            if (!require_value(i, argc, argv, "--dispatch-width")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.dispatch_width)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--issue-width") == 0) {
            if (!require_value(i, argc, argv, "--issue-width")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.issue_width)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--commit-width") == 0) {
            if (!require_value(i, argc, argv, "--commit-width")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.commit_width)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--l1-size") == 0) {
            if (!require_value(i, argc, argv, "--l1-size")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.l1.size_bytes)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--l2-size") == 0) {
            if (!require_value(i, argc, argv, "--l2-size")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.l2.size_bytes)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--l1-assoc") == 0) {
            if (!require_value(i, argc, argv, "--l1-assoc")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.l1.associativity)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--l2-assoc") == 0) {
            if (!require_value(i, argc, argv, "--l2-assoc")) {
                return false;
            }
            if (!parse_size_t_arg(argv[i], options.config.l2.associativity)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--dram-latency") == 0) {
            if (!require_value(i, argc, argv, "--dram-latency")) {
                return false;
            }
            if (!parse_int_arg(argv[i], options.config.dram_latency)) {
                return false;
            }
        } else if (std::strcmp(argv[i], "--csv") == 0) {
            options.csv_output = true;
        } else if (argv[i][0] == '-') {
            std::cerr << "Unknown option: " << argv[i] << '\n';
            return false;
        } else if (options.trace_path.empty()) {
            options.trace_path = argv[i];
        } else {
            std::cerr << "Unexpected argument: " << argv[i] << '\n';
            return false;
        }
    }

    return true;
}

SimStats run_simulation(const std::string& mode, const std::vector<Instruction>& trace,
                        const SimConfig& config) {
    if (mode == "pipeline") {
        PipelineSimulator simulator(config);
        return simulator.run(trace);
    }
    if (mode == "ooo") {
        OutOfOrderSimulator simulator(config);
        return simulator.run(trace);
    }
    InOrderSimulator simulator(config);
    return simulator.run(trace);
}

}  // namespace

int main(int argc, char* argv[]) {
    CliOptions options;
    if (!parse_options(argc, argv, options)) {
        print_usage(argv[0]);
        return 1;
    }

    if (options.trace_path.empty()) {
        print_usage(argv[0]);
        return 1;
    }

    if (options.mode != "inorder" && options.mode != "pipeline" && options.mode != "ooo") {
        std::cerr << "Invalid mode: " << options.mode << " (expected inorder, pipeline, or ooo)\n";
        return 1;
    }

    const auto trace = TraceParser::parse(options.trace_path);
    const SimStats stats = run_simulation(options.mode, trace, options.config);

    if (options.csv_output) {
        stats.print_csv_header(std::cout);
        stats.print_csv_row(std::cout, options.mode, options.trace_path, options.config);
    } else {
        std::cout << "Mode: " << options.mode << '\n';
        stats.print(std::cout);
    }

    return 0;
}
