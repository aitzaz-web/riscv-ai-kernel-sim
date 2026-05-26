#include "issue_queue.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

IssueQueue::IssueQueue(size_t capacity) : capacity_(capacity) {
    if (capacity_ == 0) {
        throw std::runtime_error("issue queue capacity must be > 0");
    }
}

bool IssueQueue::full() const {
    return entries_.size() >= capacity_;
}

bool IssueQueue::empty() const {
    return entries_.empty();
}

size_t IssueQueue::size() const {
    return entries_.size();
}

size_t IssueQueue::capacity() const {
    return capacity_;
}

bool IssueQueue::is_ready(const IssueQueueEntry& entry) {
    const bool src1_ok = entry.src1_phys == -1 || entry.src1_ready;
    const bool src2_ok = entry.src2_phys == -1 || entry.src2_ready;
    return src1_ok && src2_ok;
}

void IssueQueue::insert(IssueQueueEntry entry) {
    if (full()) {
        throw std::runtime_error("issue queue is full");
    }

    entry.sequence_num = next_sequence_num_++;
    entries_.push_back(entry);
}

void IssueQueue::reinsert(IssueQueueEntry entry) {
    if (full()) {
        throw std::runtime_error("issue queue is full");
    }

    entries_.push_back(entry);
}

void IssueQueue::wakeup(int phys_reg) {
    if (phys_reg < 0) {
        return;
    }

    for (IssueQueueEntry& entry : entries_) {
        if (entry.src1_phys == phys_reg) {
            entry.src1_ready = true;
        }
        if (entry.src2_phys == phys_reg) {
            entry.src2_ready = true;
        }
    }
}

std::vector<IssueQueueEntry> IssueQueue::select_ready(size_t issue_width) {
    std::vector<IssueQueueEntry> ready_entries;
    ready_entries.reserve(entries_.size());

    for (const IssueQueueEntry& entry : entries_) {
        if (is_ready(entry)) {
            ready_entries.push_back(entry);
        }
    }

    std::sort(ready_entries.begin(), ready_entries.end(),
              [](const IssueQueueEntry& lhs, const IssueQueueEntry& rhs) {
                  return lhs.sequence_num < rhs.sequence_num;
              });

    if (ready_entries.size() > issue_width) {
        ready_entries.resize(issue_width);
    }

    for (const IssueQueueEntry& selected : ready_entries) {
        const auto it = std::find_if(entries_.begin(), entries_.end(),
                                     [&](const IssueQueueEntry& entry) {
                                         return entry.sequence_num == selected.sequence_num;
                                     });
        if (it != entries_.end()) {
            entries_.erase(it);
        }
    }

    return ready_entries;
}

void IssueQueue::clear() {
    entries_.clear();
}
