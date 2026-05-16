#ifndef MAIN_H
#define MAIN_H

#include <systemc>
#include "util.hpp" 

struct Frequency {
    sc_dt::sc_uint<32> value;
    sc_dt::sc_uint<32> count;
    
    bool operator<(const Frequency& other) const {
        return count > other.count;
    }
};

extern sc_dt::sc_uint<64> dc_frequencies[3][DC_HUFF_MAX_CATEGORY + 1];
extern sc_dt::sc_uint<64> ac_frequencies[3][256];

void initFrequencies();
void collectFrequencies(zigzag_t block[64], int component, dct_data_t* prev_dc);

#endif
