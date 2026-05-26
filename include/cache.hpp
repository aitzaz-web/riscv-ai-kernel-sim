#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

struct CacheConfig {
    size_t size_bytes = 32 * 1024;
    size_t line_size = 64;
    size_t associativity = 4;
    int hit_latency = 4;
};

struct CacheAccessResult {
    bool hit = false;
    int latency = 0;
};

class Cache {
public:
    explicit Cache(CacheConfig config);

    CacheAccessResult access(uint64_t address);

    uint64_t accesses() const;
    uint64_t hits() const;
    uint64_t misses() const;
    double hit_rate() const;

private:
    struct CacheLine {
        uint64_t tag = 0;
        bool valid = false;
        uint64_t lru_stamp = 0;
    };

    CacheConfig config_;
    size_t num_sets_ = 0;
    size_t offset_bits_ = 0;
    size_t index_bits_ = 0;
    uint64_t index_mask_ = 0;
    std::vector<std::vector<CacheLine>> sets_;
    uint64_t accesses_ = 0;
    uint64_t hits_ = 0;
    uint64_t misses_ = 0;
    uint64_t lru_counter_ = 0;

    void validate_config() const;
    static bool is_power_of_two(size_t value);
    static size_t log2_power_of_two(size_t value);
    uint64_t tag_from_address(uint64_t address) const;
    size_t set_index_from_address(uint64_t address) const;
    void touch_line(CacheLine& line, uint64_t tag);
    void insert_line(size_t set_index, uint64_t tag);
};
