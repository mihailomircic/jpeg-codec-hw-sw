#include "huffman.hpp"
#include "main.hpp" 
#include <queue>
#include <vector>
#include <iostream>

using namespace std;
using namespace sc_core;
using namespace sc_dt;

sc_uint<64> dc_frequencies[3][DC_HUFF_MAX_CATEGORY + 1];
sc_uint<64> ac_frequencies[3][256];

void initFrequencies() {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j <= DC_HUFF_MAX_CATEGORY; ++j) dc_frequencies[i][j] = 0;
        for (int j = 0; j < 256; ++j) ac_frequencies[i][j] = 0;
    }
}

int getCategory(int val) {
    if (val == 0) return 0;
    val = abs(val);
    int cat = 0;
    while (val > 0) {
        val >>= 1;
        cat++;
    }
    return cat;
}

void collectFrequencies(zigzag_t block[64], int component, dct_data_t* prev_dc) {
    int dc_diff = block[0] - (*prev_dc);
    *prev_dc = block[0];
    int dc_category = getCategory(dc_diff);
    if (dc_category > DC_HUFF_MAX_CATEGORY) dc_category = DC_HUFF_MAX_CATEGORY;
    dc_frequencies[component][dc_category]++;

    int zero_run = 0;
    for (int k = 1; k < 64; ++k) {
        if (block[k] == 0) {
            zero_run++;
        } else {
            while (zero_run >= 16) {
                ac_frequencies[component][0xF0]++; 
                zero_run -= 16;
            }
            int category = getCategory(block[k]);
            int symbol = (zero_run << 4) | category;
            ac_frequencies[component][symbol]++;
            zero_run = 0;
        }
    }
    if (zero_run > 0) ac_frequencies[component][0x00]++; 
}

struct CompareNode {
    bool operator()(HuffmanNode* l, HuffmanNode* r) {
        return l->frequency > r->frequency;
    }
};

HuffmanNode* buildHuffmanTree(const sc_uint<64>* frequencies, int size) {
    priority_queue<HuffmanNode*, vector<HuffmanNode*>, CompareNode> pq;
    for (int i = 0; i < size; ++i) {
        if (frequencies[i] > 0) {
            pq.push(new HuffmanNode(i, frequencies[i]));
        }
    }
    if (pq.empty()) return nullptr;
    while (pq.size() > 1) {
        HuffmanNode* left = pq.top(); pq.pop();
        HuffmanNode* right = pq.top(); pq.pop();
        HuffmanNode* parent = new HuffmanNode(0, left->frequency + right->frequency);
        parent->left = left;
        parent->right = right;
        pq.push(parent);
    }
    return pq.top();
}

void generateHuffmanCodes(HuffmanNode* root, HuffmanCode* codes, unsigned int currentCode, unsigned int currentLength) {
    if (!root) return;
    if (!root->left && !root->right) {
        codes[root->value.to_uint()].code = currentCode;
        codes[root->value.to_uint()].length = currentLength;
        return;
    }
    generateHuffmanCodes(root->left, codes, (currentCode << 1), currentLength + 1);
    generateHuffmanCodes(root->right, codes, (currentCode << 1) | 1, currentLength + 1);
}

void freeHuffmanTree(HuffmanNode* root) {
    if (!root) return;
    freeHuffmanTree(root->left);
    freeHuffmanTree(root->right);
    delete root;
}


void Huffman_Codec::encode_block(Bitstream* bs, zigzag_t* block, int /*component*/, 
                        HuffmanCode* dc_codes, HuffmanCode* ac_codes, dct_data_t* prev_dc) 
{

    int dc_diff = block[0] - (*prev_dc);
    *prev_dc = block[0];
    int dc_category = getCategory(dc_diff);
    
    HuffmanCode hc = dc_codes[dc_category];
    writeBits(bs, hc.code, hc.length);
    
    if (dc_category > 0) {
        int val = dc_diff;
        if (val < 0) val = val - 1; 
        int mask = (1 << dc_category) - 1;
        writeBits(bs, val & mask, dc_category);
    }

    int zero_run = 0;
    for (int k = 1; k < 64; ++k) {
        if (block[k] == 0) {
            zero_run++;
        } else {
            while (zero_run >= 16) {
                hc = ac_codes[0xF0];
                writeBits(bs, hc.code, hc.length);
                zero_run -= 16;
            }
            int category = getCategory(block[k]);
            int symbol = (zero_run << 4) | category;
            
            hc = ac_codes[symbol];
            writeBits(bs, hc.code, hc.length);
            
            int val = block[k];
            if (val < 0) val = val - 1;
            int mask = (1 << category) - 1;
            writeBits(bs, val & mask, category);
            
            zero_run = 0;
        }
    }
    if (zero_run > 0) {
        hc = ac_codes[0x00];
        writeBits(bs, hc.code, hc.length);
    }
}

void Huffman_Codec::decode_block(Bitstream* bs, zigzag_t* block, int, 
                        HuffmanNode* dc_root, HuffmanNode* ac_root, dct_data_t* prev_dc) 
{

    for(int i=0; i<64; ++i) block[i] = 0;

    // --- DC ---
    HuffmanNode* node = dc_root;
    while (node->left || node->right) {
        int bit = readBits(bs, 1);
        if (bit) node = node->right; else node = node->left;
    }
    int dc_category = node->value.to_int();
    int dc_diff = 0;
    if (dc_category > 0) {
        int bits = readBits(bs, dc_category);
        if ((bits & (1 << (dc_category - 1))) == 0) {
            dc_diff = bits - (1 << dc_category) + 1;
        } else {
            dc_diff = bits;
        }
    }
    block[0] = (*prev_dc) + dc_diff;
    *prev_dc = block[0];

    int k = 1;
    while (k < 64) {
        node = ac_root;
        while (node->left || node->right) {
            int bit = readBits(bs, 1);
            if (bit) node = node->right; else node = node->left;
        }
        int symbol = node->value.to_int();
        
        if (symbol == 0x00) break; 
        if (symbol == 0xF0) {
            k += 16;
            continue;
        }

        int zero_run = symbol >> 4;
        int category = symbol & 0x0F;
        
        k += zero_run;
        if (k >= 64) break;

        int val = 0;
        if (category > 0) {
            int bits = readBits(bs, category);
            if ((bits & (1 << (category - 1))) == 0) {
                 val = bits - (1 << category) + 1;
            } else {
                 val = bits;
            }
        }
        block[k] = val;
        k++;
    }
}

void Huffman_Codec::b_transport(tlm::tlm_generic_payload& trans, sc_core::sc_time& delay) {
    (void)delay;

    tlm::tlm_command cmd = trans.get_command();
    sc_dt::uint64    adr = trans.get_address();
    unsigned char* ptr = trans.get_data_ptr();
    unsigned int     len = trans.get_data_length();

    if (cmd == tlm::TLM_WRITE_COMMAND) {
        
        if (adr == REG_CTRL) {
            memcpy(&reg_ctrl, ptr, len);
            if (reg_ctrl == 1) {
                
                zigzag_t zy[64], zcb[64], zcr[64];
                memcpy(zy, sram_in, sizeof(zy));
                memcpy(zcb, sram_in + sizeof(zy), sizeof(zcb));
                memcpy(zcr, sram_in + sizeof(zy) + sizeof(zcb), sizeof(zcr));

                if (hw_bs != nullptr) {
                    encode_block(hw_bs, zy, 0, dc_huffman_codes[0], ac_huffman_codes[0], &prev_dc[0]);
                    encode_block(hw_bs, zcb, 1, dc_huffman_codes[1], ac_huffman_codes[1], &prev_dc[1]);
                    encode_block(hw_bs, zcr, 2, dc_huffman_codes[2], ac_huffman_codes[2], &prev_dc[2]);
                }
                
                reg_length = 0;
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

        else if (adr == REG_LENGTH) {
            memcpy(ptr, &reg_length, len);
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


