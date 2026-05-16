#include "bitstream.hpp"
#include <systemc>
#include <iostream>

using namespace sc_dt;
using namespace std;

extern int bitstream_error_flag;

struct Bitstream {
    FILE* file;
    sc_uint<8> buffer;
    int bits_in_buffer;
    bool is_writing;
    unsigned long total_bits_written;
};

Bitstream* createBitstream(FILE* file, int is_writing) {
    Bitstream* bs = new Bitstream;
    bs->file = file;
    bs->buffer = 0;
    bs->bits_in_buffer = 0;
    bs->is_writing = (is_writing != 0);
    bs->total_bits_written = 0;
    return bs;
}

void writeBits(Bitstream* bs, unsigned int value, unsigned int length) {
    if (!bs || !bs->is_writing) return;

    bs->total_bits_written += length;

    sc_uint<32> sc_val = value;

    
    for (int i = length - 1; i >= 0; --i) {
        bool bit = sc_val[i];
        bs->buffer = (bs->buffer << 1);
        bs->buffer[0] = bit;
        bs->bits_in_buffer++;

        if (bs->bits_in_buffer == 8) {
            unsigned char byte_to_write = (unsigned char)bs->buffer.to_uint();
            if (fputc(byte_to_write, bs->file) == EOF) {
                bitstream_error_flag = 1;
            }
            bs->buffer = 0;
            bs->bits_in_buffer = 0;
        }
    }
}

unsigned int readBits(Bitstream* bs, unsigned int length) {
    if (!bs || bs->is_writing) return 0;

    sc_uint<32> value = 0;

    for (unsigned int i = 0; i < length; ++i) {
        if (bs->bits_in_buffer == 0) {
            int byte = fgetc(bs->file);
            if (byte == EOF) {
                bitstream_error_flag = 1;
                return 0;
            }
            bs->buffer = (unsigned char)byte;
            bs->bits_in_buffer = 8;
        }
     
        bool bit = bs->buffer[7]; 
        value = (value << 1);
        value[0] = bit;
        bs->buffer = (bs->buffer << 1);
        bs->bits_in_buffer--;
    }
    
    return (unsigned int)value.to_uint();
}

void flushBitstream(Bitstream* bs) {
    if (!bs || !bs->is_writing) return;

    if (bs->bits_in_buffer > 0) {
        bs->buffer = (bs->buffer << (8 - bs->bits_in_buffer));
        unsigned char byte_to_write = (unsigned char)bs->buffer.to_uint();
        fputc(byte_to_write, bs->file);
        bs->buffer = 0;
        bs->bits_in_buffer = 0;
    }
}

void closeBitstream(Bitstream* bs) {
    if (bs) {
        flushBitstream(bs);
        delete bs;
    }
}

unsigned long get_total_bits(Bitstream* bs) {
    if (!bs) return 0;
    return bs->total_bits_written;
}

