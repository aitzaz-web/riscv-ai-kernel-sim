#include "register_renamer.hpp"

#include <stdexcept>

RegisterRenamer::RegisterRenamer(size_t num_physical_registers)
    : num_physical_registers_(num_physical_registers) {
    if (num_physical_registers_ <= kNumArchRegisters) {
        throw std::runtime_error(
            "physical register count must be greater than architectural register count");
    }

    phys_ready_.assign(num_physical_registers_, true);

    for (size_t arch = 0; arch < kNumArchRegisters; ++arch) {
        arch_to_phys_[arch] = static_cast<int>(arch);
    }

    for (size_t phys = kNumArchRegisters; phys < num_physical_registers_; ++phys) {
        free_list_.push(static_cast<int>(phys));
    }
}

void RegisterRenamer::validate_arch_reg(int arch_reg) const {
    if (arch_reg < 0 || arch_reg >= static_cast<int>(kNumArchRegisters)) {
        throw std::runtime_error("invalid architectural register");
    }
}

void RegisterRenamer::validate_phys_reg(int phys_reg) const {
    if (phys_reg < 0 || phys_reg >= static_cast<int>(num_physical_registers_)) {
        throw std::runtime_error("invalid physical register");
    }
}

int RegisterRenamer::get_phys(int arch_reg) const {
    validate_arch_reg(arch_reg);
    return arch_to_phys_[static_cast<size_t>(arch_reg)];
}

bool RegisterRenamer::is_ready(int phys_reg) const {
    validate_phys_reg(phys_reg);
    return phys_ready_[static_cast<size_t>(phys_reg)];
}

void RegisterRenamer::mark_ready(int phys_reg) {
    validate_phys_reg(phys_reg);
    phys_ready_[static_cast<size_t>(phys_reg)] = true;
}

void RegisterRenamer::mark_not_ready(int phys_reg) {
    validate_phys_reg(phys_reg);
    if (phys_reg == kReservedPhysZero) {
        phys_ready_[0] = true;
        return;
    }
    phys_ready_[static_cast<size_t>(phys_reg)] = false;
}

bool RegisterRenamer::has_free_phys() const {
    return !free_list_.empty();
}

int RegisterRenamer::allocate_phys() {
    if (!has_free_phys()) {
        throw std::runtime_error("no free physical registers available");
    }

    const int phys = free_list_.front();
    free_list_.pop();
    phys_ready_[static_cast<size_t>(phys)] = true;
    return phys;
}

void RegisterRenamer::free_phys(int phys_reg) {
    if (phys_reg == kReservedPhysZero) {
        return;
    }

    validate_phys_reg(phys_reg);
    if (phys_reg < static_cast<int>(kNumArchRegisters)) {
        throw std::runtime_error("cannot free initial architectural physical register mapping");
    }

    free_list_.push(phys_reg);
}

RenameResult RegisterRenamer::rename_destination(int arch_dest) {
    if (arch_dest == -1) {
        return {-1, -1};
    }

    validate_arch_reg(arch_dest);
    if (arch_dest == 0) {
        return {0, 0};
    }

    const int old_phys = arch_to_phys_[static_cast<size_t>(arch_dest)];
    const int new_phys = allocate_phys();
    arch_to_phys_[static_cast<size_t>(arch_dest)] = new_phys;
    mark_not_ready(new_phys);

    return {new_phys, old_phys};
}

void RegisterRenamer::restore_mapping(int arch_dest, int old_phys) {
    if (arch_dest == -1) {
        return;
    }

    validate_arch_reg(arch_dest);
    validate_phys_reg(old_phys);
    arch_to_phys_[static_cast<size_t>(arch_dest)] = old_phys;
}

size_t RegisterRenamer::free_count() const {
    return free_list_.size();
}

size_t RegisterRenamer::physical_register_count() const {
    return num_physical_registers_;
}
