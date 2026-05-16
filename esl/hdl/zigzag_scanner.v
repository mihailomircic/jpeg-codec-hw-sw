`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 04/30/2026 01:27:23 PM
// Design Name: 
// Module Name: zigzag_scanner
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


module zigzag_scanner(
input wire clk,
    input wire rst_n,
    input wire start,
    output reg [5:0] mem_addr,
    output reg valid_out,
    output reg done
);

    reg [5:0] counter;
    reg scanning;

    wire [5:0] zigzag_rom [0:63];

    assign zigzag_rom[0]=6'd0; assign zigzag_rom[1]=6'd1; assign zigzag_rom[2]=6'd8; assign zigzag_rom[3]=6'd16;
    assign zigzag_rom[4]=6'd9; assign zigzag_rom[5]=6'd2; assign zigzag_rom[6]=6'd3; assign zigzag_rom[7]=6'd10;
    assign zigzag_rom[8]=6'd17; assign zigzag_rom[9]=6'd24; assign zigzag_rom[10]=6'd32; assign zigzag_rom[11]=6'd25;
    assign zigzag_rom[12]=6'd18; assign zigzag_rom[13]=6'd11; assign zigzag_rom[14]=6'd4; assign zigzag_rom[15]=6'd5;
    assign zigzag_rom[16]=6'd12; assign zigzag_rom[17]=6'd19; assign zigzag_rom[18]=6'd26; assign zigzag_rom[19]=6'd33;
    assign zigzag_rom[20]=6'd40; assign zigzag_rom[21]=6'd48; assign zigzag_rom[22]=6'd41; assign zigzag_rom[23]=6'd34;
    assign zigzag_rom[24]=6'd27; assign zigzag_rom[25]=6'd20; assign zigzag_rom[26]=6'd13; assign zigzag_rom[27]=6'd6;
    assign zigzag_rom[28]=6'd7; assign zigzag_rom[29]=6'd14; assign zigzag_rom[30]=6'd21; assign zigzag_rom[31]=6'd28;
    assign zigzag_rom[32]=6'd35; assign zigzag_rom[33]=6'd42; assign zigzag_rom[34]=6'd49; assign zigzag_rom[35]=6'd56;
    assign zigzag_rom[36]=6'd57; assign zigzag_rom[37]=6'd50; assign zigzag_rom[38]=6'd43; assign zigzag_rom[39]=6'd36;
    assign zigzag_rom[40]=6'd29; assign zigzag_rom[41]=6'd22; assign zigzag_rom[42]=6'd15; assign zigzag_rom[43]=6'd23;
    assign zigzag_rom[44]=6'd30; assign zigzag_rom[45]=6'd37; assign zigzag_rom[46]=6'd44; assign zigzag_rom[47]=6'd51;
    assign zigzag_rom[48]=6'd58; assign zigzag_rom[49]=6'd59; assign zigzag_rom[50]=6'd52; assign zigzag_rom[51]=6'd45;
    assign zigzag_rom[52]=6'd38; assign zigzag_rom[53]=6'd31; assign zigzag_rom[54]=6'd39; assign zigzag_rom[55]=6'd46;
    assign zigzag_rom[56]=6'd53; assign zigzag_rom[57]=6'd60; assign zigzag_rom[58]=6'd61; assign zigzag_rom[59]=6'd54;
    assign zigzag_rom[60]=6'd47; assign zigzag_rom[61]=6'd55; assign zigzag_rom[62]=6'd62; assign zigzag_rom[63]=6'd63;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            counter <= 6'd0;
            scanning <= 1'b0;
            valid_out <= 1'b0;
            done <= 1'b0;
            mem_addr <= 6'd0;
        end else begin
            if (start && !scanning) begin
                scanning <= 1'b1;
                counter <= 6'd0;
                done <= 1'b0;
            end
            
            if (scanning) begin
                mem_addr <= zigzag_rom[counter];
                valid_out <= 1'b1;
                
                if (counter == 6'd63) begin
                    scanning <= 1'b0;
                    done <= 1'b1;
                    counter <= 6'd0;
                end else begin
                    counter <= counter + 1'b1;
                    done <= 1'b0;
                end
            end else begin
                valid_out <= 1'b0;
                done <= 1'b0;
            end
        end
    end

endmodule

