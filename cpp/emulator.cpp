#include <cstdint>
#include <cstdio>
#include <vector>
#include <iostream>
#include <algorithm>
#include <bitset>
#include <stdexcept>
#include <string>
using namespace std;

//basics
#define ARITHMETIC_INSTRUCTION 0b0110011
#define IMMEDIATE_INSTRUCTION  0b0010011
#define LOAD_INSTRUCTION       0b0000011
#define STORE_INSTRUCTION      0b0100011
//additions
#define JAL_INSTRUCTION        0b1101111
#define JALR_INSTRUCTION       0b1100111
#define LUI_INSTRUCTION        0b0110111
#define AUIPC_INSTRUCTION      0b0010111
//new ones >:D
#define Y0_INSTRUCTION         0b1111111
#define Y1_INSTRUCTION         0b1111110
#define Y2_INSTRUCTION         0b1111100
#define Y3_INSTRUCTION         0b1111000
#define REG_SIZE 32
#define MEMORY_DEPTH 64
#define VCC_REGISTER 31

static int failures = 0;

/**
 * Macro defined to compare actual and expected values
 * for verification purposes. Keep in mind actual and expected are returned as unsigned
 * 
 * The dashes are needed after everythign to prevent error.
 * Macro syntax stuff I just learned about. Cool.
 */
#define CHECK(actual, expected) \
    do {                        \
        auto a_ = (actual);     \
        auto e_ = (expected);   \
        if (a_ != e_) {         \
            printf("FAIL: %s line %s, %s = 0x%08X, expected  0x%08X\n",                \
                   __FILE__, __LINE__, #actual, (uint32_t)actual, (uint32_t)expected); \
            failures++;         \
        }                       \
    } while (0)

//failures++;

//SCC_write

/**
* Notes: 
* - Make sure x0 is hardwired to 0
* - takes the binary input and outputs what we need
* - VCC can be explicitly written to since it's a register duh
* - x31 is also exclusively reserved for VCC. Nothing else should go there
* - fix  slli, srli, srai
* - Use the scalar reg read and write methods
* - What to do about i types for scalar_reg_r/w
* - how to efficiently throw errors?
* - Q16.16 for EVERYTHING???
* - Double check the last instruction for the while loop that its executed
* - Lots of edge cases to exhaust :(
* - Exclude x31 from the assembler and make it vcc only. So x31 being typed in throws an error
*/

/**
 * data memory - stores [MEMORY_DEPTH] values
 */
vector<uint32_t> data_memory(MEMORY_DEPTH);

struct WaveState {
    uint32_t sgpr[REG_SIZE];//x0 should be hardwired
    uint32_t exec;
    uint32_t pc;
    uint32_t scc; //zero-extended so as to be {{31'b0}, scc}
    //vgpr's
    //bool done;
};

struct DecodeInstruction {
    uint32_t instruction;
    //no IMM since thats done elsewhere
    uint8_t opcode; //7 bits
    uint8_t rd;     //5 bits
    uint8_t funct3; //3 bits
    uint8_t funct7; //7 bits
    uint8_t rs1;    //5 bits
    uint8_t rs2;    //5 bits
    //immediate?
};

/**`
 * takes in instruction and outputs the corresponding immediate
 */
struct ImmediateGenerator {
    uint32_t instruction;
    int32_t r_type; //?? be careful about testing this one
    int32_t i_type;
    int32_t s_type;
    int32_t u_type;
    int32_t j_type;
    int32_t y0_type;
    int32_t y1_type;
    int32_t y2_type;
    int32_t y3_type;
};

DecodeInstruction decode (uint32_t instr) {
    DecodeInstruction d = {};
    d.instruction = instr;
    d.opcode = instr & 0x7F;
    d.rd = (instr >> 7) & 0x1F;
    d.funct3 = (instr >> 12) & 0x7;
    d.funct7 = (instr >> 25) & 0x7F;
    d.rs1 = (instr >> 15) & 0x1F;
    d.rs2 = (instr >>  20) & 0x1F; 
    return d;
}

//return type immediate_generator
ImmediateGenerator immediate (uint32_t instr) {
    ImmediateGenerator imm = {}; //initializes all values to zero with the {}
    imm.instruction = instr;

    //no immediates for r type
    imm.r_type = 0; 

    //i type - bits 31-20, lw as well
    imm.i_type = ((int32_t)instr) >> 20;

    //s type
    int32_t bitfield_1 = ((int32_t)(instr & 0xFE000000)) >> 20; //casting was needed for 2s comp
    int32_t bitfield_2 = (instr >> 7) & 0x1F; //the rest of the zeros are inferred
    imm.s_type = bitfield_1 | bitfield_2;

    //u type
    imm.u_type = (int32_t)(instr & 0xFFFFF000);

    //j type
    int32_t  imm20    = ((int32_t)(instr & 0x80000000)) >> 11;  
    uint32_t imm10_1  = (instr >> 20) & 0x7FE;                  
    uint32_t imm11    = (instr >> 9)  & 0x800;                 
    uint32_t imm19_12 =  instr        & 0xFF000;                
    imm.j_type = imm20 | imm10_1 | imm11 | imm19_12;

    //y0 type
    imm.y0_type = 0; //no immediates for y0 type
    //y1 type
    imm.y1_type = (int32_t)(int16_t)((instr >> 7) & 0xFFFF); //yeah idek 

    //y2 type

    //y3 type
    imm.y3_type = 0;
    return imm;
}

WaveState wavestate () {
    WaveState w = {}; //zero-initializes everything (the array too)
    w.exec = 0xFFFFFFFF;
    w.pc = 0;
    w.scc = 0; //zero-extended so as to be {{31'b0}, scc}
    //vgpr's
    //w.done = false;
    return w;
}

/** 
* Input the register index (x0 -> x31) you want 
* to read from and output the register's data (32'b0)
* Note: The 'register' keyword is off-limits. C++ stuff idk. 
* Call 'register' idx instead.
*/
uint32_t scalar_reg_read(uint8_t idx, uint32_t scalar_registers[REG_SIZE]) {
    //register could be rs1 or rs2
    if (idx == 0) {
        return 0;
    } else if (idx > 0 && idx <= REG_SIZE-1) {
        return scalar_registers[idx]; //VCC included
    }
    throw out_of_range("scalar_reg_read: index out of bounds for index " + to_string(idx));
}

/**
 * input the register you want to write data to
 */
void scalar_reg_write(uint8_t idx, uint32_t data_in, uint32_t scalar_registers[REG_SIZE]) {
    if (idx == 0) {
        scalar_registers[0] = 0;
    } else if (idx > 0 && idx <= REG_SIZE-1) {
        scalar_registers[idx] = data_in;
    }
    //throw an error
}

/**
 * Chooses which immediate to select based on the instruction type. basically just a mux.
 */
int32_t choose_immediate (uint32_t instruction_type, int32_t r, int32_t i , int32_t s, int32_t u, 
                          int32_t j, int32_t y0, int32_t y1, int32_t y2, int32_t y3) {
    switch (instruction_type) {
        case ARITHMETIC_INSTRUCTION :
            return r;
        
        case IMMEDIATE_INSTRUCTION :
            return i;
       
        case LOAD_INSTRUCTION :
            return i;
     
        case STORE_INSTRUCTION :
            return s;
    
        case JAL_INSTRUCTION :
            return j;
  
        case JALR_INSTRUCTION :
            return i;
  
        case LUI_INSTRUCTION :
            return u;
    
        case AUIPC_INSTRUCTION :
            return u;
    
        case Y0_INSTRUCTION :
            return y0;
    
        case Y1_INSTRUCTION :
            return y1;
    
        case Y2_INSTRUCTION :
            return y2;
    
        case Y3_INSTRUCTION :
            return y3;
        default:
            throw out_of_range("choose_immediate: an error has occurred");
    }
}
    


void evaluate_instruction(uint32_t pc, uint32_t opcode, uint8_t funct3, uint8_t funct7,
                          uint8_t rs1, uint8_t rs2, uint8_t rd, int32_t imm /*sign-extended */,
                          uint32_t scalar_registers[REG_SIZE], uint32_t scc, uint32_t exec) {
    uint32_t data_temp;
    uint32_t a =   scalar_registers[rs1];
    uint32_t b =   scalar_registers[rs2];
    uint32_t vcc = scalar_registers[VCC_REGISTER]; //x31 tbh

    switch (opcode) {
        case ARITHMETIC_INSTRUCTION:
            switch (funct3) {
                case 0b000: //add/sub
                    switch (funct7) {
                        case 0b0000000: //add
                            data_temp = a + b;
                            scalar_reg_write(rd, data_temp, scalar_registers);
                            break;
                        case 0b0100000: //sub
                            data_temp = a - b;
                            scalar_reg_write(rd, data_temp, scalar_registers);
                            break;
                    }
                    break;

                case 0b001: //sll
                    data_temp = a << (b & 0x1F);
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b010: //mul
                    data_temp = a * b;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b011: //mulq
                    break;

                case 0b100: //xor
                    data_temp = a ^ b;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b101: //srl/sra
                    switch (funct7) {
                        case 0b0000000: //srl
                            data_temp = a >> (b & 0x1F);
                            scalar_reg_write(rd, data_temp, scalar_registers);
                            break;
                        case 0b0100000: //sra
                            data_temp = (uint32_t)((int32_t)a >> (b & 0x1F));
                            scalar_reg_write(rd, data_temp, scalar_registers);
                            break;
                    }
                    break;

                case 0b110: //or
                    data_temp = a | b;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b111: //and
                    data_temp = a & b;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;
            }
            break;

        case IMMEDIATE_INSTRUCTION: //the added uint32_t typecasting is for explicitness.
            switch (funct3) {
                case 0b000: //addi
                    data_temp = a + (uint32_t)imm;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b010: //muli
                    data_temp = a * (uint32_t)imm;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b100: //xori
                    data_temp = a ^ (uint32_t)imm;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b110: //ori
                    data_temp = a | (uint32_t)imm;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b111: //andi
                    data_temp = a & (uint32_t)imm;
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b001: //slli
                    data_temp = a << (imm & 0x1F);
                    scalar_reg_write(rd, data_temp, scalar_registers);
                    break;

                case 0b101: //srli, srai
                    switch (funct7) {
                        case 0b0000000: //srli
                            data_temp = a >> (imm & 0x1F);
                            scalar_reg_write(rd, data_temp, scalar_registers);
                            break;
                        case 0b0100000: //srai
                            data_temp = (uint32_t)((int32_t)a >> (imm & 0x1F));
                            scalar_reg_write(rd, data_temp, scalar_registers);
                            break;
                    }
                    break;
            }
            break;
        case LOAD_INSTRUCTION: //lw rd imm[11:0][rs1]

            //fetch the value at rs1 + imm[11:0] in data meomory, then write it to rd
            
            scalar_reg_write(rd, data_memory[rs1 + imm], scalar_registers);
            break;

        case STORE_INSTRUCTION: //sw rs2 rs1(imm), where rs1 + imm is address in data mem
            //sw
            data_temp = (uint32_t)imm + a;
            data_memory[data_temp] = b;
            break;
        case JAL_INSTRUCTION:

            break;
        case JALR_INSTRUCTION:
            //JALR
            break;
        case LUI_INSTRUCTION:
            //LUI
            break;
        case AUIPC_INSTRUCTION:
            //AUIPC
            break;
        case Y0_INSTRUCTION:
            switch (funct3) {
                case 0b000: //cmp_eq (signed) 
                    data_temp = ((int32_t)a == (int32_t)b) ? 1 : 0;
                    scc = data_temp;
                break;
                case 0b001: //cmp_lt (signed) 
                    data_temp = ((int32_t)a < (int32_t)b) ? 1 : 0;
                    scc = data_temp;
                break;
                case 0b010: //cmp_ge (signed) 
                    data_temp = ((int32_t)a >= (int32_t)b) ? 1 : 0;
                    scc = data_temp;
                break;
                case 0b011: //cmp_ltu (unsigned) 
                    data_temp = (a < b) ? 1 : 0;
                    scc = data_temp;
                break;
                case 0b100: //cmp_geu (unsigned)
                    data_temp = (a >= b) ? 1 : 0;
                    scc = data_temp;
                break;
            }
            break;
        case Y1_INSTRUCTION:
            switch (funct7) {
                case 0b0000000 : //cbranch_sccz
                    if (scc == 0) {
                        data_temp = pc + (imm * 2);
                        pc += data_temp;
                    }
                    break;
                case 0b0000001 : //cbranch_sccnz
                    if (scc == 1) {
                        data_temp = pc + (imm * 2);
                        pc += data_temp;
                    }
                    break;
                case 0b0000010 : //cbranch_vccz
                    if (vcc == 0x00000000) {
                        data_temp = pc + (imm * 2);
                        pc += data_temp;
                    }
                    break;
                case 0b0000011 : //cbranch_vccnz
                    if (vcc != 0x00000000) {
                        data_temp = pc + (imm * 2);
                        pc += data_temp;
                    }
                    break;
                case 0b0000100 : //cbranch_execz
                    if (exec == 0x00000000) {
                        data_temp = pc + (imm * 2);
                        pc += data_temp;
                    }   
                    break;
                case 0b0000101 : //cbranch_execnz
                    if (exec != 0x00000000) {
                        data_temp = pc + (imm * 2);
                        pc += data_temp;
                    }
                    break;
                case 0b0000110 : //barrier

                    break;
                case 0b0000111 : //waitcnt

                    break;
                case 0b0001000 : //waitcnt
                 
                    break;
                
            }
            
            break;
        case Y2_INSTRUCTION:
            switch (funct3) {
                case 0b000 : //cmov

                    break;
                case 0b010 : //cbranch_i_fork
                
                    break;
            }
            break;
        case Y3_INSTRUCTION:
            switch (funct3) {
                case 0b000 : //cbranch_join

                    break;
                case 0b010 : //abs
                
                    break;
            }
            break;
    }
}

/**
 * Dump the contents of the register to examine states. For 
 * dump type "intermediate", dump the instruction, PC, rd, rd_data, 
 * SCC, VCC
 * 
 * "Final" : dump all the contents of the reg file.
 * 
 * Apparently C++ treats array parameters like pointers. Never knew!
 */
void dump(string dump_type, uint32_t instr, uint32_t PC, uint8_t rd, uint32_t SCC, uint32_t VCC,  uint32_t scalar_registers[REG_SIZE]  ) {
    if (dump_type == "intermediate") {
        //consider the data for rd in the case where something is stored and something isnt (jal)
        printf("instruction: 0x%08X, PC: %d, rd: x%d, data in: %d, SCC: %d, VCC: %d\n", instr, PC, rd, scalar_registers[rd], SCC, VCC);
    } else if (dump_type == "final") {
        for (int i = 0; i < REG_SIZE; i++) {
            cout << " x" << i << ": " << scalar_registers[i];
            if (i % 8 == 0 && i != 0) {
                cout << "\n";
            }
        }
    }
}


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
    CHECK(scalar_reg_read(1, w.sgpr), 7u);     // x1 unaffected
}


int main() {
    test_x0_ignores_writes();
    test_x0_does_not_disturb_others();
    printf(failures ? "%d failure(s)\n" : "all passed\n", failures);
    /*0x00000013 is NOP (addi x0 x0 0) so that way nothing happens;
    vector<uint32_t> instruction_memory(MEMORY_DEPTH, 0x00000013);
    vector<uint32_t> instruction_memory = {0x00500093, 0xFFD00113, 0x402081B3};
    WaveState w = wavestate();
    uint32_t pc_idx = 0;
    while (pc_idx != instruction_memory.size()) {
        ImmediateGenerator imm = immediate(instruction_memory[pc_idx]);
        DecodeInstruction d = decode(instruction_memory[pc_idx]);
        int32_t immediate_chosen = choose_immediate(d.opcode, imm.r_type, imm.i_type, imm.s_type, imm.u_type, 
                                                   imm.j_type, imm.y0_type, imm.y1_type, imm.y2_type, imm.y3_type);
        evaluate_instruction(w.pc, d.opcode, d.funct3, d.funct7, d.rs1, d.rs2, d.rd, immediate_chosen, w.sgpr, w.scc, w.exec);
        dump("intermediate", instruction_memory[pc_idx], w.pc, d.rd, 600, 600, w.sgpr);
        w.pc += 4;
        pc_idx = w.pc/4;
    }*/
    
    return 0;
}
