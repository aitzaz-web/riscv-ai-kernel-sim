#include <iostream>
#include <stdexcept>
#include <vector>

#include "instruction.hpp"
#include "rob.hpp"

namespace {

ROBEntry make_entry(Opcode opcode, int arch_dest) {
    ROBEntry entry{};
    entry.instr.opcode = opcode;
    entry.arch_dest = arch_dest;
    return entry;
}

bool expect_true(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main() {
    ReorderBuffer rob(8);
    std::vector<uint64_t> ids;

    std::cout << "Allocated instructions:";
    for (int i = 0; i < 3; ++i) {
        const uint64_t id = rob.allocate(make_entry(Opcode::ADD, i + 1));
        ids.push_back(id);
        std::cout << ' ' << id;
    }
    std::cout << '\n';

    rob.mark_ready(ids[2]);
    std::cout << "Marked instruction " << ids[2] << " ready first\n";

    const bool can_commit_after_third =
        expect_true(!rob.can_commit(), "can_commit should be false when head is not ready");
    std::cout << "Can commit? " << (rob.can_commit() ? "true" : "false") << '\n';

    rob.mark_ready(ids[0]);
    std::cout << "Marked instruction " << ids[0] << " ready\n";

    const bool can_commit_after_head =
        expect_true(rob.can_commit(), "can_commit should be true when head is ready");
    if (!can_commit_after_head) {
        return 1;
    }

    const ROBEntry committed = rob.commit_head();
    const bool committed_first =
        expect_true(committed.id == ids[0], "commit_head should retire the oldest entry");
    std::cout << "Committed instruction " << committed.id << '\n';

    if (!can_commit_after_third || !committed_first) {
        return 1;
    }

    std::cout << "ROB test passed\n";
    return 0;
}
