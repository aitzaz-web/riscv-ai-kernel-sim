#include <iostream>

#include "functional_unit.hpp"

namespace {

IssueQueueEntry make_entry(uint64_t rob_id, Opcode opcode, int dest_phys) {
    IssueQueueEntry entry{};
    entry.rob_id = rob_id;
    entry.instr.opcode = opcode;
    entry.dest_phys = dest_phys;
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
    FunctionalUnitPool pool(FunctionalUnitConfig{});
    bool ok = true;

    ok &= expect_true(pool.can_accept(Opcode::ADD), "ALU unit should be available");
    ok &= expect_true(pool.issue(make_entry(0, Opcode::ADD, 10), 2), "ADD should issue to ALU");
    ok &= expect_true(pool.issue(make_entry(1, Opcode::MUL, 11), 3), "MUL should issue to MUL unit");
    ok &= expect_true(!pool.can_accept(Opcode::MUL), "MUL unit should be busy");
    ok &= expect_true(pool.busy_count() == 2, "two instructions should be executing");

    auto completed = pool.cycle();
    ok &= expect_true(completed.empty(), "no instruction should complete after one cycle");

    completed = pool.cycle();
    ok &= expect_true(completed.size() == 1, "ADD should complete after two cycles");
    ok &= expect_true(completed[0].rob_id == 0, "completed instruction should preserve rob id");
    ok &= expect_true(completed[0].dest_phys == 10,
                     "completed instruction should preserve destination");

    completed = pool.cycle();
    ok &= expect_true(completed.size() == 1 && completed[0].rob_id == 1,
                     "MUL should complete after three cycles");
    ok &= expect_true(pool.empty(), "pool should be empty after all units finish");

    ok &= expect_true(pool.issue(make_entry(2, Opcode::LOAD, 12), 1),
                     "LOAD should issue to MEM unit");
    ok &= expect_true(pool.available_mem_units() == 0, "MEM unit should be busy");
    completed = pool.cycle();
    ok &= expect_true(completed.size() == 1 && completed[0].instr.opcode == Opcode::LOAD,
                     "LOAD should complete after one cycle in MEM unit");

    if (!ok) {
        return 1;
    }

    std::cout << "Functional unit pool test passed\n";
    return 0;
}
