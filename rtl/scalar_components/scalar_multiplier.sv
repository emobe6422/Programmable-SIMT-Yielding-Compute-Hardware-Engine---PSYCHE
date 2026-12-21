`timescale 1ns / 1ps

/**
 * Perform 32x32 bit calculation on two signed numbers, dropping
 * the 32 most significant bits to get a 32 bit output. Manually 
 * calls DSP's (3 in total) and uses the property that there's
 * a 17 bit right shift within to chain the 3 together. Produces a 
 * valid number every 4 cycles, thus being the longest arithmetic
 * operation in my soon-to-be scalar ALU
 * 
 * Utilized 4 DSP Slices. I thought it would use 3 idk why.
 * fmax of 286MHz derived from WNS w/ 100MHZ.
 */
(* use_dsp = "yes" *)
`timescale 1ns / 1ps

module scalar_multiplier(
    input logic clk, rst,
    input logic in_valid,
    input logic [31:0] d_in_1,
    input logic [31:0] d_in_2,
    output logic out_valid,
    output logic [31:0] out
    );
    
    //Phase 1:
    logic [31:0] a_r, b_r;
    
    wire [16:0] a_l = a_r[16:0];
    wire [14:0] a_h = a_r[31:17];
    wire [16:0] b_l = b_r[16:0];
    wire [14:0] b_h = b_r[31:17];
    
    //Phase 2:
    logic [33:0] m_ll; //17 * 17
    logic [31:0] m_lh; //17 * 15
    logic [31:0] m_hl; //15 * 17
    
    //Phase 3
    logic [31:0] p_ll;  //only the low 32 bits of AL*BL matter
    logic [14:0] p_mid; //cross terms land at bit 17, so only 15 bits matter
    
    //datapath
    always_ff @(posedge clk) begin
    a_r <= d_in_1;
    b_r <= d_in_2;
    
    m_ll <= a_l * b_l;
    m_lh <= a_l * b_h;
    m_hl <= a_h * b_l;
    
    p_ll <= m_ll[31:0]; //we actually had a 34 bit result not 32
    p_mid <= m_lh[14:0] + m_hl[14:0]; //i actually dont understand this part of the reddit post

    out <= {p_ll[31:17] + p_mid, p_ll[16:0]}; //i actually dont understand this part of the reddit post
    end
  
     /* valid with active hi data reset. 
     * Every 4 cycles we have a valid number
     */
    logic [3:0] vld;
    always_ff @(posedge clk) begin
        if (rst) 
           vld <= '0;
        else 
           vld <= {vld[2:0], in_valid}; //CHEEKY! The concatenation of a new bit progressively pushes the initial valid bit up
    end 
    assign out_valid = vld[3];
endmodule
    
    
