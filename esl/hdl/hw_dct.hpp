#ifndef HW_DCT_HPP
#define HW_DCT_HPP

#include "ap_int.h"

typedef ap_int<12> dct_data_t; 

void jpeg_dct_hw(dct_data_t input_stream[64], dct_data_t output_stream[64]);

#endif

