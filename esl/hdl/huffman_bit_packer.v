`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 04/18/2026 01:28:59 PM
// Design Name: 
// Module Name: huffman_bit_packer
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


module huffman_bit_packer(

input wire clk,
    input wire rst_n,
    input wire valid_in,
    input wire [15:0] huff_code,
    input wire [4:0] code_len,
    output reg [31:0] data_out,
    output reg valid_out
);

    reg [63:0] shift_buffer;
    reg [5:0] bit_count;

    wire [63:0] next_buffer = shift_buffer | ({48'd0, huff_code} << bit_count);
    wire [5:0]  next_count  = bit_count + code_len;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            shift_buffer <= 64'd0;
            bit_count    <= 6'd0;
            data_out     <= 32'd0;
            valid_out    <= 1'b0;
        end else begin
            valid_out <= 1'b0; 
            
            if (valid_in) begin
                if (next_count >= 32) begin
                    data_out     <= next_buffer[31:0];
                    valid_out    <= 1'b1;
                    
                    shift_buffer <= next_buffer >> 32;
                    bit_count    <= next_count - 32;
                end else begin
                    shift_buffer <= next_buffer;
                    bit_count    <= next_count;
                end
            end
        end
    end

endmodule
