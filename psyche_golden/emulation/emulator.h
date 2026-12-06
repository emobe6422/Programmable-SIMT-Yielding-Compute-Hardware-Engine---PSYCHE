#pragma once
#include <cstdint>
#include <string>
using namespace std;

constexpr uint32_t REG_SIZE = 32;

/* ---- structs ---- */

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

/**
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

/* ---- function declarations ---- */
DecodeInstruction decode (uint32_t instr);

ImmediateGenerator immediate (uint32_t instr);

WaveState wavestate ();

uint32_t scalar_reg_read(uint8_t idx, uint32_t scalar_registers[REG_SIZE]);

void scalar_reg_write(uint8_t idx, uint32_t data_in, uint32_t scalar_registers[REG_SIZE]);

int32_t choose_immediate (uint32_t instruction_type, int32_t r, int32_t i , int32_t s, int32_t u, 
                          int32_t j, int32_t y0, int32_t y1, int32_t y2, int32_t y3);

void evaluate_instruction(uint32_t pc, uint32_t opcode, uint8_t funct3, uint8_t funct7,
                          uint8_t rs1, uint8_t rs2, uint8_t rd, int32_t imm /*sign-extended */,
                          uint32_t scalar_registers[REG_SIZE], uint32_t scc, uint32_t exec);

void dump(string dump_type, uint32_t instr, uint32_t PC, uint8_t rd, uint32_t SCC, uint32_t VCC,  uint32_t scalar_registers[REG_SIZE]);

