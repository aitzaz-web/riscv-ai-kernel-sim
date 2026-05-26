#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "instruction.hpp"

struct IssueQueueEntry {
    uint64_t sequence_num = 0;
    uint64_t rob_id = 0;
    Instruction instr{};
    int src1_phys = -1;
    int src2_phys = -1;
    bool src1_ready = false;
    bool src2_ready = false;
    int dest_phys = -1;
};

class IssueQueue {
public:
    explicit IssueQueue(size_t capacity);

    bool full() const;
    bool empty() const;
    size_t size() const;
    size_t capacity() const;

    void insert(IssueQueueEntry entry);
    void reinsert(IssueQueueEntry entry);
    void wakeup(int phys_reg);
    std::vector<IssueQueueEntry> select_ready(size_t issue_width);
    void clear();

private:
    size_t capacity_;
    uint64_t next_sequence_num_ = 0;
    std::vector<IssueQueueEntry> entries_;

    static bool is_ready(const IssueQueueEntry& entry);
};
