`timescale 1ns/1ps

/* Notes: 
 * - Removal of slt, sltu, slti, sltiu since cmp r1, r2 fulfills a similar task
 * - the default cases
 * - Remove branch. It's just a worse version of jal
 * - address CMP_ ...
 * - mul, mulq, muli
 * -revisit JALR/JAL
 */

module control#(
    //load/stores very up in the air
    parameter lui_opcode        = 7'b0110111,
    parameter auipc_opcode      = 7'b0010111,
    parameter jal_opcode        = 7'b1101111,
    parameter jalr_opcode       = 7'b1100111,
    //no branching
    parameter load_opcode       = 7'b0000011,
    parameter store_opcode      = 7'b0100011,
    parameter immediate_opcode  = 7'b0010011,
    parameter arithmetic_opcode = 7'b0110011,
    //new ones
    parameter y0_opcode         = 7'b1111111, //just reuse it; I deleted the normal branching
    parameter y1_opcode         = 7'b1111110, 
    parameter y2_opcode         = 7'b1111100,
    parameter y3_opcode         = 7'b1111000
    )(  
    input logic [6:0] opcode,
    input logic [2:0] funct3,
    input logic [6:0] funct7,
    output logic branch_control, mem_read, mem_to_reg, mem_write, alu_src, reg_write,
    output logic [4:0] alu_control,
    output logic jump, //unconditional jump for jal
    output logic jalr_sel, jal_sel,
    output logic pc_sel //auipc
    /*
     * New instruction stuff here
     */
    );
    
    always_comb begin
        branch_control = 0;
        mem_read       = 0;
        mem_to_reg     = 0;
        mem_write      = 0;
        alu_src        = 0;
        reg_write      = 0;
        jump           = 0;
        jal_sel        = 0;
        jalr_sel       = 0;
        pc_sel         = 0;
        alu_control    = 5'b0;
        //any more stuff needed
        
        case (opcode)
            //LUI
            lui_opcode : begin
                reg_write   = 1;
                alu_src     = 1;
                alu_control = 5'b01010;
            end
            
            //AUIPC
            auipc_opcode : begin
                pc_sel      = 1;
                alu_src     = 1;
                reg_write   = 1;
                alu_control = 5'b01011;
            end
            
            //JAL
            jal_opcode : begin
                reg_write = 1;
                jump      = 1;
                jal_sel   = 1;
                //NO ALU CONTROL
            end
            
            //JALR
            jalr_opcode : begin
                reg_write   = 1;
                alu_src     = 1;
                jalr_sel    = 1;
                jal_sel     = 1;
                jump        = 1;
                alu_control = 5'b00000;
            end
            
            //LOADS
            load_opcode : begin
                mem_read    = 1;
                mem_to_reg  = 1;  
                alu_src     = 1;               
                reg_write   = 1;
                alu_control = 5'b00000;     
            end
            
            //STORES
            store_opcode : begin
                mem_write   = 1;
                alu_src     = 1;
                alu_control = 5'b00000;
            end

            //AND, OR, XOR, ADD, SUB, MUL, MULQ, SLL, SRL, SRA
            arithmetic_opcode : begin
                reg_write = 1;
                case (funct3) 
                    3'b000 : 
                        case (funct7) 
                            7'b0100000 : alu_control = 5'b00100; //SUB
                            default    : alu_control = 5'b00000; //default to add (7'b0)
                        endcase
                    3'b001  : alu_control = 5'b00110; //SLL
                    3'b010  : alu_control = 5'b00101; //MUL
                    3'b011  : alu_control = 5'b10110; //MULQ
                    3'b100  : alu_control = 5'b00001; //xor
                    3'b101 :  //srl/sra
                        case (funct7) 
                            7'b0100000 : alu_control = 5'b01000; //SRA
                            default    : alu_control = 5'b00111; //SRL
                        endcase
                    3'b110  : alu_control = 5'b00010; //OR
                    3'b111  : alu_control = 5'b00011; //AND
                    default : alu_control = 5'b00000; //ADD
                endcase
            end
            
            //ADDI, XORI, ORI,  ANDI, SLLI, MULI, SRLI, SRAI
            immediate_opcode : begin
                reg_write = 1;
                alu_src   = 1;
                case (funct3) 
                    3'b000 : alu_control = 5'b00000; //ADDI
                    3'b100 : alu_control = 5'b00001; //XORI
                    3'b110 : alu_control = 5'b00010; //ORI
                    3'b111 : alu_control = 5'b00011; //ANDI
                    3'b001 : alu_control = 5'b00110; //SLLI
                    3'b010 :                       ; //MULI
                    3'b101 :
                        case (funct7)    
                            7'b0000000 : alu_control = 5'b00111; //SRLI
                            7'b0100000 : alu_control = 5'b01000; //SRAI uses sra
                            default    : alu_control = 5'b00111; //SRLI
                        endcase
                endcase
            end
            
            //CMP_{EQ, LT, GE, LTU, GEU}
            y0_opcode : ;
            //CBRANCH_{SCCZ/NZ, VCCZ/NZ, EXECZ/NZ}, BARRIER, WAIT_CNT, ENDPGM}
             y1_opcode : ;
            //CBRANCH_I_FORK, CMOV
            y2_opcode : ;
            //CBRANCH_JOIN, ABS
            y3_opcode : ;
        
            default : begin
                branch_control = 0;
                mem_read       = 0;
                mem_to_reg     = 0;
                mem_write      = 0;
                alu_src        = 0;
                reg_write      = 0;
                jump           = 0;
                jal_sel        = 0; 
                jalr_sel       = 0;
                pc_sel         = 0;
                alu_control    = 5'b0;
            end
        endcase
    end
endmodule
