#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>

#include "instruction.hpp"

struct ROBEntry {
    uint64_t id = 0;
    Instruction instr{};
    int arch_dest = -1;
    int phys_dest = -1;
    int old_phys_dest = -1;
    bool ready = false;
    bool completed = false;
};

class ReorderBuffer {
public:
    explicit ReorderBuffer(size_t capacity);

    bool full() const;
    bool empty() const;
    size_t size() const;
    size_t capacity() const;

    uint64_t allocate(const ROBEntry& entry);
    ROBEntry& get(uint64_t id);
    const ROBEntry& get(uint64_t id) const;

    ROBEntry& head();
    const ROBEntry& head() const;

    bool can_commit() const;
    ROBEntry commit_head();

    void mark_completed(uint64_t id);
    void mark_ready(uint64_t id);

private:
    size_t capacity_;
    uint64_t next_id_ = 0;
    std::deque<ROBEntry> entries_;

    std::deque<ROBEntry>::iterator find_entry(uint64_t id);
    std::deque<ROBEntry>::const_iterator find_entry(uint64_t id) const;
};
