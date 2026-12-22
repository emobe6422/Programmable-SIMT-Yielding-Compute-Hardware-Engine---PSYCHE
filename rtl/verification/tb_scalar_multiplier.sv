`timescale 1ns / 1ps

module tb_scalar_multiplier();
    logic clk, rst;
    logic in_valid;
    logic [31:0] d_in_1;
    logic [31:0] d_in_2;
    logic out_valid;
    logic [31:0] out;
    int errors = 0, checks = 0;

    scalar_multiplier dut(
        .clk(clk),
        .rst(rst),
        .in_valid(in_valid),
        .d_in_1(d_in_1),
        .d_in_2(d_in_2),
        .out_valid(out_valid),
        .out(out)
    );
    
    initial begin
        clk = 0;
        forever #5 clk = ~clk;
    end
   
   //Input your values on the negedge so they can be calculated on posedge
   task automatic send(input logic [31:0] a, input logic [31:0] b);
       @(negedge clk);
       d_in_1 = a;
       d_in_2 = b;
       in_valid = 1;
       @(negedge clk);
       in_valid = 0;
   endtask
   
    task automatic idle(input int n);
        in_valid = 0;
        repeat (n) @(posedge clk); //Since everything's on a posedge, stick w/ that
    endtask

   //Active-high reset. Once u do, let things settle
   task automatic reset();
        rst = 1;
        in_valid = 0;
        d_in_1 = '0;
        d_in_2 = '0;
        repeat (2) @(negedge clk);
        rst = 0;
   endtask
 
    //reference model
    function automatic int mul(input int a, input int b);
        return a*b;
    endfunction
   
   /* *
    * At this point I got pretty stuck, so I asked AI for help. It did not do
    * any of the RTL but it did give me the idea for using queues whenever
    * I have an input generated x cycles later, which I found useful to learn.
    * Still my RTL but I'm new so I consult it when I'm really lost.
    */
    
    //Scoreboard - Check output against expected output.
    logic [31:0] scoreboard_queue[$];
    
    /* Then we have to model the controls (in_valid and out_valid)
     * also since the code is non-synthesizable, use always, not always_ff
     */
    always @(posedge clk) begin
        if (rst) 
            scoreboard_queue.delete(); 
        else if (in_valid) 
            scoreboard_queue.push_back(mul(d_in_1 , d_in_2));
    end
    
    always @(posedge clk) begin
        if (!rst && out_valid) begin
            checks++;
            if (scoreboard_queue.size() == 0) begin
                $error("Should be a non-zero size"); errors++;
            end else begin
                //get the expected value and compare with real
                automatic logic [31:0] expected = scoreboard_queue.pop_front();
                if (out !== expected) begin
                    $error("product = %h, expected %h", out, expected); 
                    errors++;
                end
            end
        end
    end
   /*
    * An interesting thing I learned is that timing should be handled by assertions,
    * rather than modeled by the model in question. This makes way more sense since
    * queues don't really do anything time-wise.
    */

    //timing rule: out_valid should equal in_valid 4 cycles later
    // |-> ## == time delay of 4 clock cycles
    assert property (@(posedge clk) disable iff (rst) in_valid |-> ##4 out_valid)
        else errors++;
    
    
    

    //failure cases
    //multiply the biggest +/- numbers by each other and check output.
    //Should be truncated a lot!!
    
    //multiply by the biggest numbe |-> ##4 out_valid that will result in no truncation needed
    //probe around those points
    
    //reset in the middle of execution
   
   
    //known facts
    //Once in_valid = 1, 4 cycles later we receive a valid result
    //out valid must equal in valid 4 cycles later
    
    
    initial begin
        reset();

        send(3, 4);                          //single transaction
        idle(6);

        send(32'hFFFFFFFF, 2);               //-1 * 2
        send(32'h80000000, 32'hFFFFFFFF);    //INT_MIN * -1 (wraps)
        send(70000, 70000);                  //overflows 32 bits

        for (int i = 0; i < 1000; i++) begin //random data, random gaps
            send($urandom, $urandom);
            idle($urandom_range(0, 3));
        end

        //Drain: wait for every expected result to come out
        fork
            wait (scoreboard_queue.size() == 0);
            begin repeat (100) @(posedge clk); $error("drain timeout"); errors++; end
        join_any
        disable fork;

        if (errors == 0) $display("PASS: %0d checks", checks);
        else             $display("FAIL: %0d errors in %0d checks", errors, checks);
        $finish;
    end
endmodule
