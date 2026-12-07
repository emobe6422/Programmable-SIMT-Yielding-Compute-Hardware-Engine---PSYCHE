`timescale 1ns / 1ps 
/*
 * Notes:
 *  SCC_data = {{31'b0}, SCC}
 */

module SCC(
    input logic         clk,
    input logic         SCC_write,
    input logic  [31:0] SCC_data_in,
    output logic [31:0] SCC_data_out
    );
    
    logic register;
    
     assign SCC_data_out = register;
     
     always_ff @(posedge clk) begin
        if (SCC_write) begin
            register <= SCC_data_in;
        end
     end  
endmodule
