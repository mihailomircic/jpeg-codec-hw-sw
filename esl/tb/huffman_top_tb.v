`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 04/18/2026 03:00:15 PM
// Design Name: 
// Module Name: huffman_top_tb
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

module huffman_top_tb;

    reg clk;
    reg rst_n;
    reg valid_in;
    reg [7:0] symbol;

    wire [31:0] data_out;
    wire valid_out;

    huffman_top uut (
        .clk(clk),
        .rst_n(rst_n),
        .valid_in(valid_in),
        .symbol(symbol),
        .data_out(data_out),
        .valid_out(valid_out)
    );

    always #5 clk = ~clk;

    initial begin
        clk = 0;
        rst_n = 0;
        valid_in = 0;
        symbol = 0;
        
        #20 rst_n = 1;
        
        #10 valid_in = 1; 
        symbol = 8'h01;
        #10 valid_in = 0;
        
        #20 valid_in = 1; 
        symbol = 8'h02;
        #10 valid_in = 0;
        
        #20 valid_in = 1;
        symbol = 8'h03;
        #10 valid_in = 0;

        #50 $finish;
    end

endmodule


