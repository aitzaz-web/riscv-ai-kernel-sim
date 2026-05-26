#include "rob.hpp"

#include <stdexcept>

ReorderBuffer::ReorderBuffer(size_t capacity) : capacity_(capacity) {
    if (capacity_ == 0) {
        throw std::runtime_error("reorder buffer capacity must be > 0");
    }
}

bool ReorderBuffer::full() const {
    return entries_.size() >= capacity_;
}

bool ReorderBuffer::empty() const {
    return entries_.empty();
}

size_t ReorderBuffer::size() const {
    return entries_.size();
}

size_t ReorderBuffer::capacity() const {
    return capacity_;
}

uint64_t ReorderBuffer::allocate(const ROBEntry& entry) {
    if (full()) {
        throw std::runtime_error("reorder buffer is full");
    }

    ROBEntry allocated = entry;
    allocated.id = next_id_++;
    entries_.push_back(allocated);
    return allocated.id;
}

std::deque<ROBEntry>::iterator ReorderBuffer::find_entry(uint64_t id) {
    for (auto it = entries_.begin(); it != entries_.end(); ++it) {
        if (it->id == id) {
            return it;
        }
    }
    return entries_.end();
}

std::deque<ROBEntry>::const_iterator ReorderBuffer::find_entry(uint64_t id) const {
    for (auto it = entries_.cbegin(); it != entries_.cend(); ++it) {
        if (it->id == id) {
            return it;
        }
    }
    return entries_.cend();
}

ROBEntry& ReorderBuffer::get(uint64_t id) {
    const auto it = find_entry(id);
    if (it == entries_.end()) {
        throw std::runtime_error("reorder buffer entry not found");
    }
    return *it;
}

const ROBEntry& ReorderBuffer::get(uint64_t id) const {
    const auto it = find_entry(id);
    if (it == entries_.cend()) {
        throw std::runtime_error("reorder buffer entry not found");
    }
    return *it;
}

ROBEntry& ReorderBuffer::head() {
    if (empty()) {
        throw std::runtime_error("reorder buffer is empty");
    }
    return entries_.front();
}

const ROBEntry& ReorderBuffer::head() const {
    if (empty()) {
        throw std::runtime_error("reorder buffer is empty");
    }
    return entries_.front();
}

bool ReorderBuffer::can_commit() const {
    return !empty() && entries_.front().ready;
}

ROBEntry ReorderBuffer::commit_head() {
    if (!can_commit()) {
        throw std::runtime_error("reorder buffer head is not ready to commit");
    }

    ROBEntry committed = entries_.front();
    entries_.pop_front();
    return committed;
}

void ReorderBuffer::mark_completed(uint64_t id) {
    get(id).completed = true;
}

void ReorderBuffer::mark_ready(uint64_t id) {
    get(id).ready = true;
}
