#ifndef UTIL_H
#define UTIL_H

#include <systemc>

const int N = 8;
const int BLOCK_SIZE = N * N;

const int DC_HUFF_MAX_CATEGORY = 16;

typedef sc_dt::sc_int<12> dct_data_t;

typedef int zigzag_t;

struct Pixel {
    unsigned char b;
    unsigned char g;
    unsigned char r;
};

typedef Pixel** image_t;

#define PI 3.14159265358979323846

inline unsigned char saturator(int value, int min_val, int max_val) {
    if (value < min_val) return (unsigned char)min_val;
    if (value > max_val) return (unsigned char)max_val;
    return (unsigned char)value;
}

#endif
