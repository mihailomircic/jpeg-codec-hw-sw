#ifndef FILTER_H
#define FILTER_H

#include <systemc>
#include "util.hpp"
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include "vp_address_map.hpp"

SC_MODULE(DCT_Processor) {
    SC_CTOR(DCT_Processor) { 
    
    socket.register_b_transport(this, &DCT_Processor::b_transport);
    reg_ctrl = 0;
    reg_status = 0;
    
    }
    
    tlm_utils::simple_target_socket<DCT_Processor> socket;

    unsigned int reg_ctrl;
    unsigned int reg_status;

    unsigned char sram_in[8 * 8 * 3 * sizeof(dct_data_t)];   
    unsigned char sram_out[8 * 8 * 3 * sizeof(dct_data_t)];

    void b_transport(tlm::tlm_generic_payload& trans, sc_core::sc_time& delay);
    
    void process_block(dct_data_t rgb[N][N][3], dct_data_t y[N][N], dct_data_t cb[N][N], dct_data_t cr[N][N], 
                       const int quantMatrixLuma[N][N], const int quantMatrixChroma[N][N]);

    void deprocess_block(dct_data_t y[N][N], dct_data_t cb[N][N], dct_data_t cr[N][N], dct_data_t rgb[N][N][3],
                         const int quantMatrixLuma[N][N], const int quantMatrixChroma[N][N]);
};

void DCT(dct_data_t input[N][N], dct_data_t output[N][N]);
void IDCT(dct_data_t input[N][N], dct_data_t output[N][N]);
void Quantization(dct_data_t input[N][N], const int quantMatrix[N][N]);
void DeQuantization(dct_data_t input[N][N], const int quantMatrix[N][N]);
void zigZag(dct_data_t input[N][N], zigzag_t output[64]);
void deZigZag(dct_data_t output[N][N], zigzag_t input[64]);

extern const int QUANT_TABLE_LUMA[N][N];
extern const int QUANT_TABLE_CHROMA[N][N];

extern int max_dct_val;
extern int max_quant_val;
extern int max_huff_decode_val; 
extern int max_idct_val;

#endif
