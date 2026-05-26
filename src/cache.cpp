#include "cache.hpp"

#include <limits>
#include <stdexcept>

namespace {

bool fits_in_size_t(uint64_t value) {
    return value <= static_cast<uint64_t>(std::numeric_limits<size_t>::max());
}

}  // namespace

Cache::Cache(CacheConfig config) : config_(config) {
    validate_config();
    num_sets_ = config_.size_bytes / (config_.line_size * config_.associativity);
    offset_bits_ = log2_power_of_two(config_.line_size);
    index_bits_ = log2_power_of_two(num_sets_);
    index_mask_ = num_sets_ - 1;
    sets_.resize(num_sets_, std::vector<CacheLine>(config_.associativity));
}

bool Cache::is_power_of_two(size_t value) {
    return value > 0 && (value & (value - 1)) == 0;
}

size_t Cache::log2_power_of_two(size_t value) {
    size_t bits = 0;
    while ((static_cast<size_t>(1) << bits) < value) {
        ++bits;
    }
    return bits;
}

void Cache::validate_config() const {
    if (config_.size_bytes == 0) {
        throw std::runtime_error("cache size_bytes must be > 0");
    }
    if (config_.line_size == 0) {
        throw std::runtime_error("cache line_size must be > 0");
    }
    if (!is_power_of_two(config_.line_size)) {
        throw std::runtime_error("cache line_size must be a power of two");
    }
    if (config_.associativity == 0) {
        throw std::runtime_error("cache associativity must be > 0");
    }
    if (config_.size_bytes % (config_.line_size * config_.associativity) != 0) {
        throw std::runtime_error("cache size_bytes must be divisible by line_size * associativity");
    }

    const size_t num_sets = config_.size_bytes / (config_.line_size * config_.associativity);
    if (num_sets == 0) {
        throw std::runtime_error("cache configuration produces zero sets");
    }
    if (!is_power_of_two(num_sets)) {
        throw std::runtime_error("cache number of sets must be a power of two");
    }
}

uint64_t Cache::tag_from_address(uint64_t address) const {
    const size_t shift = offset_bits_ + index_bits_;
    if (shift >= 64) {
        return 0;
    }
    return address >> shift;
}

size_t Cache::set_index_from_address(uint64_t address) const {
    const uint64_t shifted = address >> offset_bits_;
    return static_cast<size_t>(shifted & index_mask_);
}

void Cache::touch_line(CacheLine& line, uint64_t tag) {
    line.valid = true;
    line.tag = tag;
    line.lru_stamp = ++lru_counter_;
}

void Cache::insert_line(size_t set_index, uint64_t tag) {
    auto& set = sets_[set_index];
    for (auto& line : set) {
        if (!line.valid) {
            touch_line(line, tag);
            return;
        }
    }

    size_t victim = 0;
    uint64_t oldest = set[0].lru_stamp;
    for (size_t i = 1; i < set.size(); ++i) {
        if (set[i].lru_stamp < oldest) {
            oldest = set[i].lru_stamp;
            victim = i;
        }
    }
    touch_line(set[victim], tag);
}

CacheAccessResult Cache::access(uint64_t address) {
    if (!fits_in_size_t(address)) {
        throw std::runtime_error("cache address exceeds supported range");
    }

    ++accesses_;
    const uint64_t tag = tag_from_address(address);
    const size_t set_index = set_index_from_address(address);
    auto& set = sets_[set_index];

    for (auto& line : set) {
        if (line.valid && line.tag == tag) {
            ++hits_;
            touch_line(line, tag);
            return {true, config_.hit_latency};
        }
    }

    ++misses_;
    insert_line(set_index, tag);
    return {false, config_.hit_latency};
}

uint64_t Cache::accesses() const {
    return accesses_;
}

uint64_t Cache::hits() const {
    return hits_;
}

uint64_t Cache::misses() const {
    return misses_;
}

double Cache::hit_rate() const {
    if (accesses_ == 0) {
        return 0.0;
    }
    return static_cast<double>(hits_) / static_cast<double>(accesses_);
}
