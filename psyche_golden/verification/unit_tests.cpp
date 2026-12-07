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

/**
 * s_addi - 
 */
void s_addi_overflow() {
    WaveState w = wavestate();
    //test negative number added to negative imm
    scalar_reg_write(22, -617, w.sgpr);
    uint32_t instruction_1 = 0x800b0393; //addi x7, x22, -2048
    ImmediateGenerator imm = immediate(instruction_1);
    DecodeInstruction d = decode(instruction_1);
    int32_t immediate_chosen = choose_immediate(d.opcode, imm.r_type, imm.i_type, imm.s_type, imm.u_type, 
                                                imm.j_type, imm.y0_type, imm.y1_type, imm.y2_type, imm.y3_type);
    evaluate_instruction(w.pc, d.opcode, d.funct3, d.funct7, d.rs1, d.rs2, d.rd, immediate_chosen, w.sgpr, w.scc, w.exec);
    CHECK(scalar_reg_read(7, w.sgpr), (uint32_t)-2665);



    
    
}



/**
 * s_add - test for overflow. Silently wrap around
 */
void s_add_overflow() {
    WaveState w = wavestate();

}

int main() {
    test_x0_ignores_writes();
    test_x0_does_not_disturb_others();
    s_addi_overflow();
    printf(failures ? "%d failure(s)\n" : "all passed\n", failures);
    return 0;
}
