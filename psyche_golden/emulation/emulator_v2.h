#pragma once
#include <cstdint>
#include <string>
using namespace std;

constexpr uint32_t SCALAR_REG_SIZE = 59;
constexpr uint32_t VECTOR_REG_SIZE = 128;
constexpr uint32_t THREAD_COUNT = 32;

struct WavefrontState {
    uint32_t sgpr_file[SCALAR_REG_SIZE]; //#1
    uint32_t exec;
    uint32_t pc;
    uint32_t scc; //{{31'b0}, scc}
    //vgpr's
    //bool done;
};

struct DecodeSMEM { //S_LOAD_DWORD, S_DCACHE_INV
    uint32_t instruction;
    uint8_t opcode;
    /*
     * STUFF HERE
     */
};

struct DecodeSOP2 { //S_{ADD, SUB, MUL, XOR, LSHL, LSHR, ASHR, AND, OR}
    uint32_t instruction;
    uint8_t opcode;
    uint8_t sdst;
    uint8_t ssrc0;
    uint8_t ssrc1;
};

struct DecodeSOPK { //S_ADD, S_MULK, S_CBRANCH_I_FORK
    uint32_t instruction;
    uint8_t opcode;
    uint8_t sdst;
    int32_t simm16;
};

struct DecodeSOP1 { //S_{CMOV, NOT, getPC, setPC, swapPC, CBRANCH_JOIN, ABS}
    uint32_t instruction;
    uint8_t sdst;
    uint8_t opcode;
    uint8_t ssrc0;
};

struct DecodeSOPC { //S_CMP_{...}
    uint32_t instruction;
    uint8_t opcode;
    uint8_t ssrc0;
    uint8_t ssrc1;
};

struct DecodeSOPP { //S_{NOP, ENDPGM, BRANCH, CBRANCH_{SCC(Z/NZ), VCC(Z/NZ), EXEC(Z/NZ)}, BARRIER, WAITCNT, SLEEP, SETPRIO, ICACHE_INV}
    uint32_t instruction;
    uint8_t opcode;
    int32_t simm16;
};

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


/* ---- function declarations ---- */
DecodeSMEM decodeSMEM (uint32_t instr);

DecodeSOP2 decodeSOP2 (uint32_t instr);

DecodeSOPK decodeSOPK (uint32_t instr);

DecodeSOP1 decodeSOP1 (uint32_t instr);

DecodeSOPC decodeSOPC (uint32_t instr);

DecodeSOPP decodeSOPP (uint32_t instr);
