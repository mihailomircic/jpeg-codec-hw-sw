#include "filter.hpp"
#include <cmath>
#include <iostream>

using namespace std;
using namespace sc_core;

int max_dct_val = 0;
int max_quant_val = 0;
int max_huff_decode_val = 0;
int max_idct_val = 0;

const int QUANT_TABLE_LUMA[N][N] = {
    {16, 11, 10, 16, 24, 40, 51, 61},
    {12, 12, 14, 19, 26, 58, 60, 55},
    {14, 13, 16, 24, 40, 57, 69, 56},
    {14, 17, 22, 29, 51, 87, 80, 62},
    {18, 22, 37, 56, 68, 109, 103, 77},
    {24, 35, 55, 64, 81, 104, 113, 92},
    {49, 64, 78, 87, 103, 121, 120, 101},
    {72, 92, 95, 98, 112, 100, 103, 99}
};

const int QUANT_TABLE_CHROMA[N][N] = {
    {17, 18, 24, 47, 99, 99, 99, 99},
    {18, 21, 26, 66, 99, 99, 99, 99},
    {24, 26, 56, 99, 99, 99, 99, 99},
    {47, 66, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99}
};

const int ZIGZAG_ORDER[64] = {
    0,  1,  5,  6, 14, 15, 27, 28,
    2,  4,  7, 13, 16, 26, 29, 42,
    3,  8, 12, 17, 25, 30, 41, 43,
    9, 11, 18, 24, 31, 40, 44, 53,
   10, 19, 23, 32, 39, 45, 52, 54,
   20, 22, 33, 38, 46, 51, 55, 60,
   21, 34, 37, 47, 50, 56, 59, 61,
   35, 36, 48, 49, 57, 58, 62, 63
};

void DCT_Processor::process_block(dct_data_t rgb[N][N][3], dct_data_t y[N][N], dct_data_t cb[N][N], dct_data_t cr[N][N], 
                   const int quantMatrixLuma[N][N], const int quantMatrixChroma[N][N]) 
{
    
    wait(10, SC_NS);

    dct_data_t tempY[N][N], tempCb[N][N], tempCr[N][N];
    for(int i=0; i<N; i++) {
        for(int j=0; j<N; j++) {
            int R = rgb[i][j][0].to_int();
            int G = rgb[i][j][1].to_int();
            int B = rgb[i][j][2].to_int();
            int Y_val  = ( 19595 * R + 38469 * G +  7472 * B ) >> 16;
            int Cb_val = (-11059 * R - 21709 * G + 32768 * B ) >> 16;
            int Cr_val = ( 32768 * R - 27439 * G -  5329 * B ) >> 16;
            tempY[i][j]  = Y_val - 128; 
            tempCb[i][j] = Cb_val;
            tempCr[i][j] = Cr_val;
        }
    }
    DCT(tempY, y); DCT(tempCb, cb); DCT(tempCr, cr);
    
    for(int i=0; i<N; i++) {
        for(int j=0; j<N; j++) {
            if (abs(y[i][j].to_int()) > max_dct_val) max_dct_val = abs(y[i][j].to_int());
            if (abs(cb[i][j].to_int()) > max_dct_val) max_dct_val = abs(cb[i][j].to_int());
            if (abs(cr[i][j].to_int()) > max_dct_val) max_dct_val = abs(cr[i][j].to_int());
        }
    }
    
    Quantization(y, quantMatrixLuma);
    Quantization(cb, quantMatrixChroma);
    Quantization(cr, quantMatrixChroma);
    
    for(int i=0; i<N; i++) {
        for(int j=0; j<N; j++) {
            if (abs(y[i][j].to_int()) > max_quant_val) max_quant_val = abs(y[i][j].to_int());
            if (abs(cb[i][j].to_int()) > max_quant_val) max_quant_val = abs(cb[i][j].to_int());
            if (abs(cr[i][j].to_int()) > max_quant_val) max_quant_val = abs(cr[i][j].to_int());
        }
    }
    
}

void DCT_Processor::deprocess_block(dct_data_t y[N][N], dct_data_t cb[N][N], dct_data_t cr[N][N], dct_data_t rgb[N][N][3],
                     const int quantMatrixLuma[N][N], const int quantMatrixChroma[N][N]) 
{
    wait(10, SC_NS); 

    for(int i=0; i<N; i++) {
        for(int j=0; j<N; j++) {
            if (abs(y[i][j].to_int()) > max_huff_decode_val) max_huff_decode_val = abs(y[i][j].to_int());
            if (abs(cb[i][j].to_int()) > max_huff_decode_val) max_huff_decode_val = abs(cb[i][j].to_int());
            if (abs(cr[i][j].to_int()) > max_huff_decode_val) max_huff_decode_val = abs(cr[i][j].to_int());
        }
    }

    dct_data_t tempY[N][N], tempCb[N][N], tempCr[N][N];
    DeQuantization(y, quantMatrixLuma);
    DeQuantization(cb, quantMatrixChroma);
    DeQuantization(cr, quantMatrixChroma);
    
    IDCT(y, tempY); IDCT(cb, tempCb); IDCT(cr, tempCr);

    for(int i=0; i<N; i++) {
        for(int j=0; j<N; j++) {
            if (abs(tempY[i][j].to_int()) > max_idct_val) max_idct_val = abs(tempY[i][j].to_int());
            if (abs(tempCb[i][j].to_int()) > max_idct_val) max_idct_val = abs(tempCb[i][j].to_int());
            if (abs(tempCr[i][j].to_int()) > max_idct_val) max_idct_val = abs(tempCr[i][j].to_int());
        }
    }

    for(int i=0; i<N; i++) {
        for(int j=0; j<N; j++) {
            int Y_val = tempY[i][j].to_int() + 128;
            int Cb_val = tempCb[i][j].to_int();
            int Cr_val = tempCr[i][j].to_int();
            int r = Y_val + (( 91881 * Cr_val ) >> 16);
            int g = Y_val - (( 22554 * Cb_val + 46802 * Cr_val ) >> 16);
            int b = Y_val + (( 116130 * Cb_val ) >> 16);
            rgb[i][j][0] = saturator(r, 0, 255);
            rgb[i][j][1] = saturator(g, 0, 255);
            rgb[i][j][2] = saturator(b, 0, 255);
        }
    }
}

void DCT(dct_data_t input[N][N], dct_data_t output[N][N]) {
    double temp[N][N];
    double alpha, beta;
    for (int u = 0; u < N; u++) {
        for (int v = 0; v < N; v++) {
            if (u == 0) alpha = 1.0 / sqrt(2.0); else alpha = 1.0;
            if (v == 0) beta = 1.0 / sqrt(2.0); else beta = 1.0;
            double sum = 0.0;
            for (int x = 0; x < N; x++) {
                for (int y = 0; y < N; y++) {
                    sum += input[x][y] * cos((2 * x + 1) * u * PI / 16.0) * cos((2 * y + 1) * v * PI / 16.0);
                }
            }
            temp[u][v] = 0.25 * alpha * beta * sum;
        }
    }
    for(int i=0; i<N; i++) for(int j=0; j<N; j++) output[i][j] = (int)round(temp[i][j]);
}

void IDCT(dct_data_t input[N][N], dct_data_t output[N][N]) {
    double temp[N][N];
    for (int x = 0; x < N; x++) {
        for (int y = 0; y < N; y++) {
            double sum = 0.0;
            for (int u = 0; u < N; u++) {
                for (int v = 0; v < N; v++) {
                    double alpha = (u == 0) ? 1.0 / sqrt(2.0) : 1.0;
                    double beta = (v == 0) ? 1.0 / sqrt(2.0) : 1.0;
                    sum += alpha * beta * input[u][v] * cos((2 * x + 1) * u * PI / 16.0) * cos((2 * y + 1) * v * PI / 16.0);
                }
            }
            temp[x][y] = 0.25 * sum;
        }
    }
    for(int i=0; i<N; i++) for(int j=0; j<N; j++) output[i][j] = (int)round(temp[i][j]);
}

void Quantization(dct_data_t input[N][N], const int quantMatrix[N][N]) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            input[i][j] = input[i][j] / quantMatrix[i][j];
        }
    }
}

void DeQuantization(dct_data_t input[N][N], const int quantMatrix[N][N]) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            input[i][j] = input[i][j] * quantMatrix[i][j];
        }
    }
}

void zigZag(dct_data_t input[N][N], zigzag_t output[64]) {
    int idx = 0;
    for (int i = 0; i < 64; ++i) {
        int row = ZIGZAG_ORDER[i] / 8;
        int col = ZIGZAG_ORDER[i] % 8;
        output[idx++] = (zigzag_t)input[row][col]; 
    }
}

void deZigZag(dct_data_t output[N][N], zigzag_t input[64]) {
    for (int i = 0; i < 64; ++i) {
        int row = ZIGZAG_ORDER[i] / 8;
        int col = ZIGZAG_ORDER[i] % 8;
        output[row][col] = input[i];
    }
}

void DCT_Processor::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    (void)delay;
    tlm::tlm_command cmd = trans.get_command();
    sc_dt::uint64    adr = trans.get_address();
    unsigned char* ptr = trans.get_data_ptr();
    unsigned int     len = trans.get_data_length();

    if (cmd == tlm::TLM_WRITE_COMMAND) {
        
        if (adr == REG_CTRL) {
            memcpy(&reg_ctrl, ptr, len);
            if (reg_ctrl == 1) {
                dct_data_t yq[8][8], cbq[8][8], crq[8][8];
                dct_data_t rgb_in[8][8][3];
                
                memcpy(rgb_in, sram_in, sizeof(rgb_in));
                
                process_block(rgb_in, yq, cbq, crq, QUANT_TABLE_LUMA, QUANT_TABLE_CHROMA);
                
                memcpy(sram_out, yq, sizeof(yq));
                memcpy(sram_out + sizeof(yq), cbq, sizeof(cbq));
                memcpy(sram_out + sizeof(yq) + sizeof(cbq), crq, sizeof(crq));

                reg_status = 1;
                reg_ctrl = 0;
            }
        } 

        else if (adr >= REG_DATA_IN && adr < (REG_DATA_IN + sizeof(sram_in))) {
            memcpy(&sram_in[adr - REG_DATA_IN], ptr, len);
        }
        
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } 
    
    else if (cmd == tlm::TLM_READ_COMMAND) {
        if (adr == REG_STATUS) {
            memcpy(ptr, &reg_status, len);
        } 
        else if (adr >= REG_DATA_OUT && adr < (REG_DATA_OUT + sizeof(sram_out))) {
            memcpy(ptr, &sram_out[adr - REG_DATA_OUT], len);
            reg_status = 0;
        }

        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } 
    
    else {
        trans.set_response_status(tlm::TLM_COMMAND_ERROR_RESPONSE);
    }
}



