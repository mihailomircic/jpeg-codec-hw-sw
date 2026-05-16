`timescale 1ns / 1ps

module rle_encoder (
    input wire clk,
    input wire rst_n,
    input wire valid_in,
    input wire [15:0] data_in,
    input wire block_done, 
    output reg valid_out,
    output reg [7:0] symbol_out
);

    reg [3:0] zero_count;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            zero_count <= 4'd0;
            valid_out <= 1'b0;
            symbol_out <= 8'd0;
        end else begin
            if (valid_in) begin
                if (data_in == 16'd0) begin
                    if (zero_count == 4'd15) begin
                        symbol_out <= 8'hF0; 
                        valid_out <= 1'b1;
                        zero_count <= 4'd0;
                    end else begin
                        zero_count <= zero_count + 1'b1;
                        valid_out <= 1'b0;
                    end
                end else begin
                    symbol_out <= {zero_count, 4'h1}; 
                    valid_out <= 1'b1;
                    zero_count <= 4'd0;
                end
            end else if (block_done) begin
                symbol_out <= 8'h00; 
                valid_out <= 1'b1;
                zero_count <= 4'd0;
            end else begin
                valid_out <= 1'b0;
            end
        end
    end

endmodule

