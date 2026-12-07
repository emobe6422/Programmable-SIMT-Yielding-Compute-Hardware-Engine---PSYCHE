`timescale 1ns / 1ps

/* Notes: 
 *  - B_imm removed
 *  - y0_imm removed
 *  - y3_imm removed
 */

module imm_gen(
    //R does not have an immediate value
    input  logic [31:0] instruction,
    output logic [31:0] I_immediate,
    output logic [31:0] S_immediate,
    output logic [31:0] U_immediate,
    output logic [31:0] J_immediate,
    output logic [31:0] y1_immediate,
    output logic [31:0] y2_immediate
    
    );
    
    always_comb begin
        I_immediate  = { {20{instruction[31]}}, instruction[31:20] };
        S_immediate  = { {20{instruction[31]}}, instruction[31:25], instruction[11:7] };
        U_immediate  = { instruction[31:12], 12'b0 };
        J_immediate  = { {11{instruction[31]}}, instruction[31], instruction[19:12], instruction[20], instruction[30:21], 1'b0};
        y1_immediate = {{16{instruction[22]}},instruction[22:7]};
        y2_immediate = {{16{instruction[30]}},instruction[30:15]};
    end   
endmodule
