#include "check.h"
#include "../emulation/emulator.h"

static int failures = 0;

/**
 * Establishes an instance of the WaveState struct (spgr, exec, pc, scc),
 * then tries to see if we can overwrite x0, which should be hardwired to zero.
 * Passes if we write a nonzero value to x0 and x0 still equals zero anyway
 */
void test_x0_ignores_writes() {
    WaveState w = wavestate();
    scalar_reg_write(0, 0xDEADBEEF, w.sgpr); 
    CHECK(scalar_reg_read(0, w.sgpr), (uint32_t)0);
}

/**
 * PURELY AI-GENERATED TEST
 */
void test_x0_does_not_disturb_others() {
    WaveState w = wavestate();
    scalar_reg_write(1, 7, w.sgpr);
    scalar_reg_write(0, 0xDEADBEEF, w.sgpr);
    CHECK(scalar_reg_read(1, w.sgpr), (uint32_t)7);     // x1 unaffected
}

int main() {
    test_x0_ignores_writes();
    test_x0_does_not_disturb_others();
    printf(failures ? "%d failure(s)\n" : "all passed\n", failures);
    return 0;
}