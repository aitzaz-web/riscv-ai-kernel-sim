#include <iostream>

#include "register_renamer.hpp"

namespace {

bool expect_true(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main() {
    RegisterRenamer renamer(128);

    bool ok = true;
    ok &= expect_true(renamer.get_phys(1) == 1, "x1 should initially map to p1");
    ok &= expect_true(renamer.is_ready(1), "p1 should initially be ready");
    ok &= expect_true(renamer.free_count() == 96, "p32-p127 should start free");

    const RenameResult none = renamer.rename_destination(-1);
    ok &= expect_true(none.new_phys == -1 && none.old_phys == -1,
                     "rename_destination(-1) should return {-1, -1}");

    const RenameResult x0 = renamer.rename_destination(0);
    ok &= expect_true(x0.new_phys == 0 && x0.old_phys == 0,
                     "rename_destination(0) should return {0, 0}");

    const RenameResult x3 = renamer.rename_destination(3);
    ok &= expect_true(x3.old_phys == 3, "x3 should start mapped to p3");
    ok &= expect_true(x3.new_phys == 32, "x3 should rename to first free physical register");
    ok &= expect_true(renamer.get_phys(3) == 32, "arch_to_phys mapping should update");
    ok &= expect_true(!renamer.is_ready(32), "new physical register should be not ready");

    renamer.mark_ready(32);
    ok &= expect_true(renamer.is_ready(32), "mark_ready should make p32 ready");

    renamer.mark_not_ready(0);
    ok &= expect_true(renamer.is_ready(0), "p0 should remain ready after mark_not_ready(0)");

    renamer.restore_mapping(3, x3.old_phys);
    ok &= expect_true(renamer.get_phys(3) == 3, "restore_mapping should restore old mapping");

    renamer.free_phys(32);
    ok &= expect_true(renamer.free_count() == 96, "freed register should return to free list");

    if (!ok) {
        return 1;
    }

    std::cout << "Register renamer test passed\n";
    return 0;
}
