`timescale 1ns / 1ps
/**
 * - s0 is ALWAYS 0
 * - VCC is s58, but it must be ensured by the user/software that it is not overwritten
 * - pipelining concerns!
 */

module sgpr_file#(
    parameter NUM_SGPRS = 59
    )(
    input logic clk, //no reset needed
    input logic [6:0] ssrc0,
    input logic [6:0] ssrc1,
    input logic [5:0] sdst,
    input logic [31:0] sgpr_in,
    input logic sgpr_write,
    output logic [31:0] sgpr_out_0,
    output logic [31:0] sgpr_out_1
    );
    
    logic [31:0] registers [0:NUM_SGPRS-1];
    
    //read
    always_comb begin
        sgpr_out_0 = (ssrc0 == '0) ? '0 : registers[ssrc0];
        sgpr_out_1 = (ssrc1 == '0) ? '0 : registers[ssrc1];
    end
    //write
    always_ff @(posedge clk) begin
        if (sgpr_write) begin
            if (sdst == '0)
                registers[0] <= '0;
            else
                registers[sdst] <= sgpr_in;
        end
    end
endmodule
