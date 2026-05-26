#pragma once

#include <cstdint>
#include <iosfwd>

struct SimStats {
    uint64_t instructions = 0;
    uint64_t cycles = 0;

    double ipc() const;
    void print(std::ostream& os) const;
};
