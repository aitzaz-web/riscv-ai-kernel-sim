#include "stats.hpp"

#include <iomanip>
#include <iostream>

double SimStats::ipc() const {
    if (cycles == 0) {
        return 0.0;
    }
    return static_cast<double>(instructions) / static_cast<double>(cycles);
}

void SimStats::print(std::ostream& os) const {
    os << std::fixed << std::setprecision(3);
    os << "Instructions: " << instructions << '\n';
    os << "Cycles: " << cycles << '\n';
    os << "IPC: " << ipc() << '\n';
}
