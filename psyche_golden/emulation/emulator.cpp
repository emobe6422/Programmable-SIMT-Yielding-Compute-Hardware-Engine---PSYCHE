#include "emulator_v2.h"
#include <cstdio>
#include <vector>
#include <iostream>
#include <algorithm>
#include <bitset>
#include <stdexcept>

/**
 * Notes:
 * #1. Should the sgpr file go there if it is global to all vgpr's?
 * #2. Vector decode needs refining
 * #3. Im gonna need to switch to <= 128 sGPRs but not yet
 */

//Scalar indicators
#define SOP2 0b000
#define SOPK 0b001
#define SOP1 0b010
#define SOPC 0b011
#define SOPP 0b100
//Vector indicators #2
#define VOP2 0b00
#define VOP1 0b01
#define VOPC 0b10
#define VMEM 0b11

#define THREAD_COUNT 32
#define SGPR_COUNT   59
#define VCC          59
#define EXEC         60


/**
 * Scalar General Purpose File. Represents a read-only
 * L1 cache. Coherency point (whatever that means idek yet)
 * is the R/W L2 cache shared by it and the Vector L1 cache.
 * 59 sGPRs that can serve as operands or SDSTs and 59-63 are
 * reserved for VCC, EXEC, VCCZ, EXECZ and SCC respectively. 59 and 60
 * are R/W, 61 and 62 are R/O and 63 is source only. It is up to the user 
 * to ensure nothing besides VCC and EXEC are written into VCC and EXEC
 * (ex: if you use s59 instead of vcc)
 */
uint32_t scalar_memory[SGPR_COUNT+2] = {}; //+2 for VCC and EXEC since they R/W
uint32_t vccz =  (scalar_memory[VCC] == 0) ? 1 : 0;
uint32_t execz = (scalar_memory[EXEC] == 0) ? 1 : 0;
uint32_t scc; //0 or 1



/*
struct DecodeVOP2 {
    uint32_t instruction;
    uint8_t opcode;
};

struct DecodeVOP1 {
    uint32_t instruction;
    uint8_t opcode;
};

struct DecodeVOPC {
    uint32_t instruction;
    uint8_t opcode;
};

struct DecodeVMEM {
    uint32_t instruction;
    uint8_t opcode;
};
*/


DecodeSMEM decodeSMEM (uint32_t instr) {
    DecodeSMEM decSOP = {};
    decSOP.instruction = instr;
    decSOP.opcode = (instr >> 22) & 0x1F;
    /*
     * STUFF HERE
     */
    return decSOP;
}

DecodeSOP2 decodeSOP2 (uint32_t instr) {
    DecodeSOP2 decSOP = {};
    decSOP.instruction = instr;
    decSOP.opcode = (instr >> 20) & 0x7F;
    decSOP.sdst   = (instr >> 14) & 0x3F;
    decSOP.ssrc0  = instr & 0x7F;
    decSOP.ssrc1  = (instr >> 7) & 0x7F;
    return decSOP;
}

DecodeSOPK decodeSOPK (uint32_t instr) {
    DecodeSOPK decSOP = {};
    decSOP.instruction = instr;
    decSOP.opcode = (instr >> 22) & 0x1F;
    decSOP.sdst   = (instr >> 16) & 0x3F;
    //sign extend to be 32 bits long
    decSOP.simm16 = (int32_t)(int16_t)(instr & 0xFFFF);
    return decSOP;
}

DecodeSOP1 decodeSOP1 (uint32_t instr) {
    DecodeSOP1 decSOP = {};
    decSOP.instruction = instr;
    decSOP.sdst   = (instr >> 15) & 0x3F;
    decSOP.opcode = (instr >>  7) & 0xFF;
    decSOP.ssrc0  = instr & 0x7F;
    return decSOP;
}

DecodeSOPC decodeSOPC (uint32_t instr) {
    DecodeSOPC decSOP = {};
    decSOP.instruction = instr;
    decSOP.opcode = (instr >> 14) & 0x7F;
    decSOP.ssrc0  = instr & 0x7F;
    decSOP.ssrc1  = (instr >> 7) & 0x7F;
    return decSOP;
}

DecodeSOPP decodeSOPP (uint32_t instr) {
    DecodeSOPP decSOP = {};
    decSOP.instruction = instr;
    decSOP.opcode = (instr >> 16) & 0x7F;
    decSOP.simm16 = (int32_t)(int16_t)(instr & 0xFFFF);
    return decSOP;
}

int main () {
    uint32_t instruction_1 = 0x8000C101; //s_add_u32 s3, s1, s2
    DecodeSOP2 object = decodeSOP2(instruction_1);

    //instruction[31] = 1 ? scalar : vector;
    switch ((instruction_1 >> 31) & 0x1) {
        case 1:
            cout << "scalar" << endl;
            switch ((instruction_1 >> 27) & 0x7) {
                case SOP2: 
                    printf("SOP2\n");
                    printf("sdst: 0x%06X\n",   object.sdst);
                    printf("ssrc0: 0x%07X\n",  object.ssrc0);
                    printf("ssrc1: 0x%07X\n",  object.ssrc1);
                    printf("opcode: 0x%07X\n", object.opcode);
                break;
                
                case SOPK: 
                    cout << "SOPK";
                break;
                
                /*case SOP1:
                    cout << "SOP1";
                break;
                case SOPC:
                    cout << "SOPC";
                break;
                case SOPP:
                    cout << "SOPP";
                break;*/
            }
        break;

        case 0:
            cout << "vector";
        break;
    }


    
    return 0;
}
