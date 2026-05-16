#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <cstdio>

struct Bitstream;

extern int bitstream_error_flag;

Bitstream* createBitstream(FILE* file, int is_writing);
void writeBits(Bitstream* bs, unsigned int value, unsigned int length);
unsigned int readBits(Bitstream* bs, unsigned int length);
void flushBitstream(Bitstream* bs);
void closeBitstream(Bitstream* bs);
unsigned long get_total_bits(Bitstream* bs);

#endif // BITSTREAM_H
