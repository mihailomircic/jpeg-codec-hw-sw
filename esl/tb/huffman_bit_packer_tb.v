`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 04/18/2026 01:44:22 PM
// Design Name: 
// Module Name: huffman_bit_packer_tb
// Project Name: 
// Target Devices: 
// Tool Versions: 
// Description: 
// 
// Dependencies: 
// 
// Revision:
// Revision 0.01 - File Created
// Additional Comments:
// 
//////////////////////////////////////////////////////////////////////////////////


module huffman_bit_packer_tb;

    reg clk;
    reg rst_n;
    reg valid_in;
    reg [15:0] huff_code;
    reg [4:0] code_len;

    wire [31:0] data_out;
    wire valid_out;

    huffman_bit_packer uut (
        .clk(clk),
        .rst_n(rst_n),
        .valid_in(valid_in),
        .huff_code(huff_code),
        .code_len(code_len),
        .data_out(data_out),
        .valid_out(valid_out)
    );

    always #5 clk = ~clk;

    initial begin
        clk = 0;
        valid_in = 0;
        huff_code = 0;
        code_len = 0;
        
        rst_n = 0;
        #20 rst_n = 1;
        
        #10;
        valid_in = 1;
        huff_code = 16'h0ABC;
        code_len = 5'd12;
        #10 valid_in = 0;
        
        #20;
        valid_in = 1;
        huff_code = 16'h7FFF;
        code_len = 5'd15;
        #10 valid_in = 0;
        
        #20;
        valid_in = 1;
        huff_code = 16'h03AA;
        code_len = 5'd10;
        #10 valid_in = 0;

        #50 $finish;
    end

endmodule

