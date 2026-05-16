#ifndef IMGUTIL_H
#define IMGUTIL_H

#include "util.hpp"


image_t allocateImage(unsigned int width, unsigned int height);

void freeImage(image_t image, unsigned int width, unsigned int height);

void getBlock8(image_t image, unsigned int x, unsigned int y, dct_data_t block[N][N][3], unsigned int width, unsigned int height);

void setBlock8(image_t image, unsigned int x, unsigned int y, dct_data_t block[N][N][3], unsigned int width, unsigned int height);

image_t readBMP(const char* filename, unsigned int* width, unsigned int* height);

void writeBMP(const char* filename, image_t image, unsigned int width, unsigned int height);

#endif
