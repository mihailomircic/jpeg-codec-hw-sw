`timescale 1ns / 1ps

module encode_block_top (
    input wire clk,
    input wire rst_n,
    input wire start_block,
    input wire [15:0] pixel_data,
    output wire [5:0] mem_addr,
    output wire [31:0] data_out,
    output wire valid_out,
    output wire block_done
);

    wire zigzag_valid;
    wire zigzag_done;
    wire [7:0] rle_symbol;
    wire rle_valid;
    wire [15:0] huff_code_w;
    wire [4:0] code_len_w;
    wire huff_valid;

    zigzag_scanner u_zigzag (
        .clk(clk), .rst_n(rst_n), .start(start_block),
        .mem_addr(mem_addr), .valid_out(zigzag_valid), .done(zigzag_done)
    );

    rle_encoder u_rle (
        .clk(clk), .rst_n(rst_n), .valid_in(zigzag_valid),
        .data_in(pixel_data), .block_done(zigzag_done), 
        .valid_out(rle_valid), .symbol_out(rle_symbol)
    );

    huffman_encoder u_huff_enc (
        .clk(clk), .rst_n(rst_n), .valid_in(rle_valid), .symbol(rle_symbol),
        .valid_out(huff_valid), .huff_code(huff_code_w), .code_len(code_len_w)
    );

    huffman_bit_packer u_bit_packer (
        .clk(clk), .rst_n(rst_n), .valid_in(huff_valid),
        .huff_code(huff_code_w), .code_len(code_len_w),
        .data_out(data_out), .valid_out(valid_out)
    );

    assign block_done = zigzag_done;

endmodule

