#include "hw_dct.hpp"

typedef ap_int<24> accum_t;

const ap_int<10> DCT_COEFF[8][8] = {
    { 91,  91,  91,  91,  91,  91,  91,  91},
    {126, 106,  71,  25, -25, -71,-106,-126},
    {118,  49, -49,-118,-118, -49,  49, 118},
    {106, -25,-126, -71,  71, 126,  25,-106},
    { 91, -91, -91,  91,  91, -91, -91,  91},
    { 71,-126,  25, 106,-106, -25, 126, -71},
    { 49,-118, 118, -49, -49, 118,-118,  49},
    { 25, -71, 106,-126, 126,-106,  71, -25}
};

void hw_dct_1d(dct_data_t input[8][8], dct_data_t output[8][8]) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            #pragma HLS PIPELINE II=1
            accum_t sum = 0;
            for (int k = 0; k < 8; k++) {
                sum += DCT_COEFF[i][k] * input[k][j];
            }
            output[i][j] = (dct_data_t)(sum >> 8); 
        }
    }
}

void jpeg_dct_hw(dct_data_t input_stream[64], dct_data_t output_stream[64]) {
    #pragma HLS INTERFACE axis port=input_stream
    #pragma HLS INTERFACE axis port=output_stream
    #pragma HLS INTERFACE s_axilite port=return bundle=CTRL_BUS

    dct_data_t local_in[8][8];
    dct_data_t temp_block[8][8];
    dct_data_t temp_transposed[8][8];
    dct_data_t out_transposed[8][8];
    dct_data_t local_out[8][8];

	#pragma HLS ARRAY_PARTITION variable=local_in complete dim=0
    #pragma HLS ARRAY_PARTITION variable=temp_block complete dim=0
    #pragma HLS ARRAY_PARTITION variable=temp_transposed complete dim=0
    #pragma HLS ARRAY_PARTITION variable=out_transposed complete dim=0
    #pragma HLS ARRAY_PARTITION variable=local_out complete dim=0

    for(int i = 0; i < 64; i++) {
        #pragma HLS PIPELINE II=1
        local_in[i/8][i%8] = input_stream[i];
    }

    hw_dct_1d(local_in, temp_block);
    
    for(int i = 0; i < 8; i++) {
        for(int j = 0; j < 8; j++) {
            #pragma HLS PIPELINE II=1
            temp_transposed[i][j] = temp_block[j][i];
        }
    }

    hw_dct_1d(temp_transposed, out_transposed);

    for(int i = 0; i < 8; i++) {
        for(int j = 0; j < 8; j++) {
            #pragma HLS PIPELINE II=1
            local_out[i][j] = out_transposed[j][i];
        }
    }

    for(int i = 0; i < 64; i++) {
        #pragma HLS PIPELINE II=1
        output_stream[i] = local_out[i/8][i%8];
    }
}


