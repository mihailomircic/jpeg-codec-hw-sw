#include "imgUtil.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>

using namespace std;

image_t allocateImage(unsigned int width, unsigned int height) {
    image_t img = new Pixel*[height];
    for (unsigned int i = 0; i < height; i++) {
        img[i] = new Pixel[width];
    }
    return img;
}

void freeImage(image_t image, unsigned int width, unsigned int height) {
    (void)width;
    for (unsigned int i = 0; i < height; i++) {
        delete[] image[i];
    }
    delete[] image;
}

void getBlock8(image_t image, unsigned int x, unsigned int y, dct_data_t block[N][N][3], unsigned int width, unsigned int height) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (y + i < height && x + j < width) {
                block[i][j][0] = (int)image[y + i][x + j].r;
                block[i][j][1] = (int)image[y + i][x + j].g;
                block[i][j][2] = (int)image[y + i][x + j].b;
            } else {
                block[i][j][0] = 0; block[i][j][1] = 0; block[i][j][2] = 0;
            }
        }
    }
}

void setBlock8(image_t image, unsigned int x, unsigned int y, dct_data_t block[N][N][3], unsigned int width, unsigned int height) {
    auto local_saturator = [](int val) -> unsigned char { 
        if (val < 0) return 0;
        if (val > 255) return 255;
        return (unsigned char)val;
    };

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (y + i < height && x + j < width) {
                image[y + i][x + j].r = local_saturator(block[i][j][0].to_int());
                image[y + i][x + j].g = local_saturator(block[i][j][1].to_int());
                image[y + i][x + j].b = local_saturator(block[i][j][2].to_int());
            }
        }
    }
}

image_t readBMP(const char* filename, unsigned int* width, unsigned int* height) {
    FILE* f = fopen(filename, "rb");
    if(!f) { cerr << "Error: Cannot open file " << filename << endl; return NULL; }
    unsigned char header[54];
    if (fread(header, 1, 54, f) != 54) { cerr << "Error: Invalid BMP header" << endl; fclose(f); return NULL; }
    if (header[0] != 'B' || header[1] != 'M') { cerr << "Error: Not a BMP file" << endl; fclose(f); return NULL; }
    unsigned int dataOffset = *(unsigned int*)&header[10];
    *width = *(int*)&header[18];
    *height = *(int*)&header[22];
    fseek(f, dataOffset, SEEK_SET);
    int size = 3 * (*width) * (*height);
    unsigned char* data = new unsigned char[size];
    fread(data, 1, size, f);
    fclose(f);
    image_t img = allocateImage(*width, *height);
    int padding = (4 - ((*width * 3) % 4)) % 4;
    int dataIdx = 0;
    for(unsigned int i = 0; i < *height; i++) {
        for(unsigned int j = 0; j < *width; j++) {
             img[*height - 1 - i][j].b = data[dataIdx++];
             img[*height - 1 - i][j].g = data[dataIdx++];
             img[*height - 1 - i][j].r = data[dataIdx++];
        }
        dataIdx += padding;
    }
    delete[] data;
    return img;
}

void writeBMP(const char* filename, image_t image, unsigned int width, unsigned int height) {
    FILE* f = fopen(filename, "wb");
    unsigned char bmpfileheader[14] = {'B','M', 0,0,0,0, 0,0, 0,0, 54,0,0,0};
    unsigned char bmpinfoheader[40] = {40,0,0,0, 0,0,0,0, 0,0,0,0, 1,0, 24,0};
    unsigned char bmppad[3] = {0,0,0};
    int filesize = 54 + 3*width*height;
    bmpfileheader[ 2] = (unsigned char)(filesize    );
    bmpfileheader[ 3] = (unsigned char)(filesize>> 8);
    bmpfileheader[ 4] = (unsigned char)(filesize>>16);
    bmpfileheader[ 5] = (unsigned char)(filesize>>24);
    bmpfileheader[10] = 54;
    bmpinfoheader[ 4] = (unsigned char)(width    );
    bmpinfoheader[ 5] = (unsigned char)(width>> 8);
    bmpinfoheader[ 6] = (unsigned char)(width>>16);
    bmpinfoheader[ 7] = (unsigned char)(width>>24);
    bmpinfoheader[ 8] = (unsigned char)(height    );
    bmpinfoheader[ 9] = (unsigned char)(height>> 8);
    bmpinfoheader[10] = (unsigned char)(height>>16);
    bmpinfoheader[11] = (unsigned char)(height>>24);
    fwrite(bmpfileheader,1,14,f);
    fwrite(bmpinfoheader,1,40,f);
    for(unsigned int i=0; i<height; i++) {
        for(unsigned int j=0; j<width; j++) {
            unsigned char rgb[3];
            rgb[0] = image[height-1-i][j].b;
            rgb[1] = image[height-1-i][j].g;
            rgb[2] = image[height-1-i][j].r;
            fwrite(rgb, 3, 1, f);
        }
        fwrite(bmppad,1,(4-(width*3)%4)%4,f);
    }
    fclose(f);
}
