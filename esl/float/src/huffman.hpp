#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <systemc>
#include "bitstream.hpp"
#include "util.hpp" 
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include "vp_address_map.hpp"

struct HuffmanCode {
    unsigned int code;
    unsigned int length;
};

struct HuffmanNode {
    sc_dt::sc_uint<32> value;     
    sc_dt::sc_uint<64> frequency; 
    HuffmanNode *left, *right;

    HuffmanNode(sc_dt::sc_uint<32> v, sc_dt::sc_uint<64> f) 
        : value(v), frequency(f), left(nullptr), right(nullptr) {}
};

SC_MODULE(Huffman_Codec) {
  public:
    tlm_utils::simple_target_socket<Huffman_Codec> socket;
    
    Bitstream* hw_bs;
    dct_data_t prev_dc[3];

    unsigned int reg_ctrl;
    unsigned int reg_status;
    unsigned int reg_length;

    unsigned char sram_in[8 * 8 * 3 * sizeof(dct_data_t)];
    unsigned char sram_out[4096];

    void b_transport(tlm::tlm_generic_payload& trans, sc_core::sc_time& delay);
    
    SC_HAS_PROCESS(Huffman_Codec);
    
    Huffman_Codec(sc_core::sc_module_name name) : sc_module(name) {
    
        socket.register_b_transport(this, &Huffman_Codec::b_transport);
        reg_ctrl = 0;
        reg_status = 0;
        reg_length = 0;
        
        hw_bs = nullptr;
        prev_dc[0] = 0; prev_dc[1] = 0; prev_dc[2] = 0;
    }

    void encode_block(Bitstream* bs, zigzag_t* block, int component, 
                      HuffmanCode* dc_codes, HuffmanCode* ac_codes, dct_data_t* prev_dc);

    void decode_block(Bitstream* bs, zigzag_t* block, int component, 
                      HuffmanNode* dc_root, HuffmanNode* ac_root, dct_data_t* prev_dc);
};

extern sc_dt::sc_uint<64> dc_frequencies[3][DC_HUFF_MAX_CATEGORY + 1];
extern sc_dt::sc_uint<64> ac_frequencies[3][256];

extern HuffmanCode dc_huffman_codes[3][DC_HUFF_MAX_CATEGORY + 1];
extern HuffmanCode ac_huffman_codes[3][256];

void initFrequencies();
void collectFrequencies(zigzag_t block[64], int component, dct_data_t* prev_dc);

HuffmanNode* buildHuffmanTree(const sc_dt::sc_uint<64>* frequencies, int size);
void generateHuffmanCodes(HuffmanNode* root, HuffmanCode* codes, unsigned int currentCode, unsigned int currentLength);
void freeHuffmanTree(HuffmanNode* root);

#endif
