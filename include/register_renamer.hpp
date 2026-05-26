#pragma once

#include <array>
#include <cstddef>
#include <queue>
#include <vector>

struct RenameResult {
    int new_phys = -1;
    int old_phys = -1;
};

class RegisterRenamer {
public:
    static constexpr size_t kNumArchRegisters = 32;
    static constexpr int kReservedPhysZero = 0;

    explicit RegisterRenamer(size_t num_physical_registers = 128);

    int get_phys(int arch_reg) const;
    bool is_ready(int phys_reg) const;
    void mark_ready(int phys_reg);
    void mark_not_ready(int phys_reg);

    bool has_free_phys() const;
    int allocate_phys();
    void free_phys(int phys_reg);

    RenameResult rename_destination(int arch_dest);
    void restore_mapping(int arch_dest, int old_phys);

    size_t free_count() const;
    size_t physical_register_count() const;

private:
    size_t num_physical_registers_;
    std::array<int, kNumArchRegisters> arch_to_phys_{};
    std::vector<bool> phys_ready_;
    std::queue<int> free_list_;

    void validate_arch_reg(int arch_reg) const;
    void validate_phys_reg(int phys_reg) const;
};
