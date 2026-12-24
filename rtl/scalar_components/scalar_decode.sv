/*
 * First identify SOP2 since that contains no branching. Then a SOPK that excludes cbranch_i_fork/
 * Then make a SOP1 that excludes cbranch_join. Lastly SOPP that excludes branch, cbranch_{SCC, VCC, EXEC}
 *
 * I would need hardware outside of the design to ensure no cbranches end up here. Return to later
 */

module scalar_decode #(
    parameter SOP2 = 3'b000,
    parameter SOPK = 3'b001,
    parameter SOP1 = 3'b010,
    parameter SOPC = 3'b011,
    parameter SOPP = 3'b100,
    parameter SMEM = 3'b101
    )
    (
    input  logic [31:0] instruction,
    //SMEM exclusive
    output logic [7:0]  offset,
    output logic [5:0]  sbase,
    //SALU + some SMEM
    output logic [6:0]  opcode, //opcode can actually be variable size, so dont count certain bits accordingly 
    output logic [6:0]  ssrc0, 
    output logic [6:0]  ssrc1, 
    output logic [5:0]  sdst,
    output logic [15:0] simm16,
    output logic [2:0] scalar_type
    );
    
    //make sure that everything gets initialized to zero so at least theres a value
    //Testing: 3 of each kinds: 1 min opcode, 1 max opcode, 1 intermediate opcode, all the branches
    
    always_comb begin
        opcode = '0;
        ssrc0  = '0;
        ssrc1  = '0;
        sdst   = '0;
        simm16 = '0;
        offset = '0;
        sbase  = '0;
        scalar_type = instruction[29:27];
        case (scalar_type)
            SOP2 : begin
                ssrc0  = instruction[6:0];
                ssrc1  = instruction[13:7];
                sdst   = instruction[19:14];
                opcode = instruction[26:20];
            end
            SOPK : begin //ensure cbranch_i_fork excluded!!! (Test case)
                simm16 = instruction[15:0];
                sdst   = instruction[21:16];
                opcode = instruction[26:22];
            end
            SOP1 : begin //ensure cbranch_join excluded!!! (Test case)
                ssrc0  = instruction[6:0];
                opcode = instruction[14:7];
                sdst   = instruction[20:15];
            end
            SOPC : begin
                ssrc0  = instruction[6:0];
                ssrc1  = instruction[13:7];
                opcode = instruction[20:14];
            end
            SOPP : begin //ensure branch, cbranch_{SCC, VCC, EXEC}{Z/NZ} excluded!!! (Test case)
                simm16 = instruction[15:0];
                opcode = instruction[22:16];
            end   
        endcase
    end
endmodule
