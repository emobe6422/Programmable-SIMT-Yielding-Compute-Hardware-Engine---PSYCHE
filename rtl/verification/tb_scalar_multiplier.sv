`timescale 1ns / 1ps

module tb_scalar_multiplier();
    logic clk, rst;
    logic in_valid;
    logic [31:0] d_in_1;
    logic [31:0] d_in_2;
    logic out_valid;
    logic [31:0] out;

    scalar_multiplier dut(
        .clk(clk),
        .in_valid(in_valid),
        .d_in_1(d_in_1),
        .d_in_2(d_in_2),
        .out_valid(out_valid),
        .out(out)
    );

    always #5 clk = ~clk;
    
    initial begin
    
        $finish;
    end
endmodule
