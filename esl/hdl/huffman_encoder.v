`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 04/18/2026 02:27:57 PM
// Design Name: 
// Module Name: huffman_encoder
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


module huffman_encoder(
    input wire clk,
    input wire rst_n,
    input wire valid_in,
    input wire [7:0] symbol,
    
    output reg valid_out,
    output reg [15:0] huff_code,
    output reg [4:0] code_len
);

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            valid_out <= 1'b0;
            huff_code <= 16'd0;
            code_len  <= 5'd0;
        end else begin
            if (valid_in) begin
                valid_out <= 1'b1;
                
                case (symbol)
                    8'h01: begin
                        huff_code <= 16'h0ABC; 
                        code_len  <= 5'd12;
                    end
                    8'h02: begin
                        huff_code <= 16'h7FFF; 
                        code_len  <= 5'd15;
                    end
                    8'h03: begin
                        huff_code <= 16'h03AA; 
                        code_len  <= 5'd10;
                    end
                    default: begin
                        huff_code <= 16'h0000;
                        code_len  <= 5'd0;
                        valid_out <= 1'b0;
                    end
                endcase
            end else begin
                valid_out <= 1'b0;
            end
        end
    end

endmodule
