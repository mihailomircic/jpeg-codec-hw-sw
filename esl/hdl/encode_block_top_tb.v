`timescale 1ns / 1ps

module encode_block_top_tb();

    reg clk;
    reg rst_n;
    reg start_block;
    
    reg [15:0] pixel_memory [0:63];
    wire [15:0] pixel_data;
    wire [5:0] mem_addr;
    
    wire [31:0] data_out;
    wire valid_out;
    wire block_done;

    encode_block_top uut (
        .clk(clk), .rst_n(rst_n), .start_block(start_block),
        .pixel_data(pixel_data), .mem_addr(mem_addr),
        .data_out(data_out), .valid_out(valid_out), .block_done(block_done)
    );

    assign pixel_data = pixel_memory[mem_addr];

    always #5 clk = ~clk;

    integer i;

    initial begin
        for (i = 0; i < 64; i = i + 1) begin
            pixel_memory[i] = 16'd0;
        end
        pixel_memory[0] = 16'd15;
        pixel_memory[1] = 16'd42;
        pixel_memory[5] = 16'd88; 

        clk = 0; rst_n = 0; start_block = 0;

        #20; rst_n = 1;
        #20; start_block = 1;
        #10; start_block = 0;

        wait(block_done == 1'b1);
        
        #50;
        $display("Simulacija uspesno zavrsena. Blok je obradjen!");
        $finish;
    end

endmodule

