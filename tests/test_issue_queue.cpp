#include <iostream>

#include "issue_queue.hpp"

namespace {

IssueQueueEntry make_entry(uint64_t rob_id, int src1_phys, int src2_phys, bool src1_ready,
                           bool src2_ready) {
    IssueQueueEntry entry{};
    entry.rob_id = rob_id;
    entry.instr.opcode = Opcode::ADD;
    entry.src1_phys = src1_phys;
    entry.src2_phys = src2_phys;
    entry.src1_ready = src1_ready;
    entry.src2_ready = src2_ready;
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
    IssueQueue queue(8);
    bool ok = true;

    queue.insert(make_entry(0, 1, 2, true, false));
    queue.insert(make_entry(1, 3, -1, false, true));
    queue.insert(make_entry(2, 4, 5, true, false));

    ok &= expect_true(queue.size() == 3, "queue should contain 3 entries");
    ok &= expect_true(queue.select_ready(4).empty(),
                     "no instruction should issue before operands are ready");

    queue.wakeup(2);
    const auto first_issue = queue.select_ready(1);
    ok &= expect_true(first_issue.size() == 1, "one ready instruction should issue");
    ok &= expect_true(first_issue[0].rob_id == 0,
                     "oldest ready instruction should issue first");
    ok &= expect_true(first_issue[0].sequence_num == 0,
                     "oldest ready instruction should have lowest sequence number");

    queue.wakeup(3);
    queue.wakeup(4);
    queue.wakeup(5);
    const auto second_issue = queue.select_ready(2);
    ok &= expect_true(second_issue.size() == 2, "two ready instructions should issue");
    ok &= expect_true(second_issue[0].rob_id == 1, "rob 1 should issue before rob 2");
    ok &= expect_true(second_issue[1].rob_id == 2, "rob 2 should issue second");
    ok &= expect_true(queue.empty(), "queue should be empty after all ready entries issue");

    queue.clear();
    ok &= expect_true(queue.empty(), "clear should remove all entries");

    if (!ok) {
        return 1;
    }

    std::cout << "Issue queue test passed\n";
    return 0;
}
