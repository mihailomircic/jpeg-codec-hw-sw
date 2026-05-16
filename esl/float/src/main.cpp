#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cmath>
#include <stdint.h>
#include <iostream>
#include <iomanip>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include "vp_address_map.hpp"
#include "vp_interconnect.hpp"

#ifndef _STDINT_H
typedef unsigned short uint16_t;
typedef unsigned int   uint32_t;
typedef int            int32_t;
#endif

#include "util.hpp" 
#include "main.hpp"
#include "bitstream.hpp"
#include "huffman.hpp"
#include "filter.hpp" 
#include "imgUtil.hpp"

using namespace std;
using namespace sc_core;
using namespace sc_dt;

extern int max_dct_val;
extern int max_quant_val;
extern int max_huff_decode_val;
extern int max_idct_val;

int bitstream_error_flag = 0;

HuffmanCode dc_huffman_codes[3][DC_HUFF_MAX_CATEGORY + 1];
HuffmanCode ac_huffman_codes[3][256];
HuffmanNode* dc_huffman_trees[3];
HuffmanNode* ac_huffman_trees[3];

void calculatePSNR(const char* file1, const char* file2) {
    unsigned int w1, h1, w2, h2;
    image_t img1 = readBMP(file1, &w1, &h1);
    image_t img2 = readBMP(file2, &w2, &h2);

    if (!img1 || !img2) {
        cout << "[ERROR] Cannot open images." << endl;
        return;
    }

    if (w1 != w2 || h1 != h2) {
        cout << "[ERROR] Image dimensions do not match." << endl;
        return;
    }

    double mse = 0.0;
    long total_pixels = w1 * h1;
    
    for (unsigned int i = 0; i < h1; i++) {
        for (unsigned int j = 0; j < w1; j++) {
            double diffR = (double)img1[i][j].r - (double)img2[i][j].r;
            double diffG = (double)img1[i][j].g - (double)img2[i][j].g;
            double diffB = (double)img1[i][j].b - (double)img2[i][j].b;
            
            mse += (diffR * diffR + diffG * diffG + diffB * diffB);
        }
    }
    mse /= (total_pixels * 3.0);

    cout << "------------------------------------------" << endl;
    cout << "QUALITY METRICS:" << endl;
    cout << "MSE: " << mse << endl;

    if (mse == 0) {
        cout << "PSNR: Infinite (Images are identical)" << endl;
    } else {
        double psnr = 10.0 * log10((255.0 * 255.0) / mse);
        cout << "PSNR: " << psnr << " dB" << endl;
    }
    cout << "------------------------------------------" << endl;

    freeImage(img1, w1, h1);
    freeImage(img2, w2, h2);
}

void write_simplified_jpeg_header(Bitstream* bs, unsigned int width, unsigned int height) {
    writeBits(bs, 0xFFD8, 16); writeBits(bs, 0xFFE0, 16); writeBits(bs, 0x0010, 16);
    writeBits(bs, 0x4A464946, 32); writeBits(bs, 0x0101, 16); writeBits(bs, 0x00, 8);
    writeBits(bs, 0x0001, 16); writeBits(bs, 0x0001, 16); writeBits(bs, 0x00, 8); writeBits(bs, 0x00, 8);
    writeBits(bs, 0xFFC0, 16); writeBits(bs, 0x0011, 16); writeBits(bs, 0x08, 8);
    writeBits(bs, height, 16); writeBits(bs, width, 16); writeBits(bs, 0x03, 8);
    writeBits(bs, 0x01, 8); writeBits(bs, 0x22, 8); writeBits(bs, 0x00, 8);
    writeBits(bs, 0x02, 8); writeBits(bs, 0x11, 8); writeBits(bs, 0x01, 8);
    writeBits(bs, 0x03, 8); writeBits(bs, 0x11, 8); writeBits(bs, 0x01, 8);
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) writeBits(bs, QUANT_TABLE_LUMA[i][j], 8);
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) writeBits(bs, QUANT_TABLE_CHROMA[i][j], 8);
    for (int comp = 0; comp < 3; ++comp) {
        for (int i = 0; i <= DC_HUFF_MAX_CATEGORY; ++i) writeBits(bs, (unsigned int)dc_frequencies[comp][i].to_uint(), 32);
        for (int i = 0; i < 256; ++i) writeBits(bs, (unsigned int)ac_frequencies[comp][i].to_uint(), 32);
    }
}

void read_simplified_jpeg_header(Bitstream* bs, unsigned int* width, unsigned int* height) {
    readBits(bs, 16); readBits(bs, 16); readBits(bs, 16); readBits(bs, 32);
    readBits(bs, 16); readBits(bs, 8); readBits(bs, 16); readBits(bs, 16);
    readBits(bs, 8); readBits(bs, 8); readBits(bs, 16); readBits(bs, 16);
    readBits(bs, 8); *height = readBits(bs, 16); *width = readBits(bs, 16);
    readBits(bs, 8); readBits(bs, 8); readBits(bs, 8); readBits(bs, 8);
    readBits(bs, 8); readBits(bs, 8); readBits(bs, 8); readBits(bs, 8);
    readBits(bs, 8); readBits(bs, 8);
    for (int i=0; i<64; ++i) readBits(bs, 8);
    for (int i=0; i<64; ++i) readBits(bs, 8);
    for (int comp = 0; comp < 3; ++comp) {
        sc_uint<64> f_dc[DC_HUFF_MAX_CATEGORY + 1];
        sc_uint<64> f_ac[256];
        for (int i = 0; i <= DC_HUFF_MAX_CATEGORY; ++i) f_dc[i] = readBits(bs, 32);
        dc_huffman_trees[comp] = buildHuffmanTree(f_dc, DC_HUFF_MAX_CATEGORY + 1);
        for (int i = 0; i < 256; ++i) f_ac[i] = readBits(bs, 32);
        ac_huffman_trees[comp] = buildHuffmanTree(f_ac, 256);
    }
}

long getFileSize(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fclose(f);
    return size;
}

SC_MODULE(Testbench) {
    DCT_Processor dct_proc;
    Huffman_Codec huff_proc;

    int argc;
    char** argv;

    SC_HAS_PROCESS(Testbench);
    Testbench(sc_module_name name, int _argc, char** _argv) 
        : sc_module(name), dct_proc("dct_processor"), huff_proc("huffman_codec"), argc(_argc), argv(_argv) 
    {
        SC_THREAD(run_test);
    }

    tlm_utils::simple_initiator_socket<Testbench> cpu_socket;
    
    void bus_write(sc_dt::uint64 addr, unsigned char* data, int length) {
        tlm::tlm_generic_payload trans;
        sc_time delay = sc_time(10, SC_NS);
        
        trans.set_command(tlm::TLM_WRITE_COMMAND);
        trans.set_address(addr);
        trans.set_data_ptr(data);
        trans.set_data_length(length);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
        
        cpu_socket->b_transport(trans, delay);
        wait(delay);
    }

    void bus_read(sc_dt::uint64 addr, unsigned char* data, int length) {
        tlm::tlm_generic_payload trans;
        sc_time delay = sc_time(10, SC_NS);
        
        trans.set_command(tlm::TLM_READ_COMMAND);
        trans.set_address(addr);
        trans.set_data_ptr(data);
        trans.set_data_length(length);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
        
        cpu_socket->b_transport(trans, delay);
        wait(delay);
    }
    

    void run_test() {
        if (argc < 4) {
            cout << "Usage:" << endl;
            cout << "  Compress:   ./compressor -c input.bmp output.bin" << endl;
            cout << "  Decompress: ./compressor -d output.bin output.bmp" << endl;
            cout << "  Check PSNR: ./compressor -q original.bmp reconstructed.bmp" << endl;
            sc_stop();
            return;
        }

        if (strcmp(argv[1], "-q") == 0) {
            calculatePSNR(argv[2], argv[3]);
            sc_stop();
            return;
        }

        const char* input_filename = argv[2];
        const char* output_filename = argv[3];

        if (strcmp(argv[1], "-c") == 0) {
            cout << "\nPOCETAK KOMPRESIJE" << endl;
            unsigned int width, height;
            image_t input_image = readBMP(input_filename, &width, &height);
            if (!input_image) { sc_stop(); return; }

            initFrequencies();
            dct_data_t prev_dc_collect[3] = {0, 0, 0}; 

            for (unsigned int y_block = 0; y_block < height; y_block += N) {
                for (unsigned int x_block = 0; x_block < width; x_block += N) {
                    dct_data_t rgb[N][N][3], yq[N][N], cbq[N][N], crq[N][N];
                    zigzag_t zy[64], zcb[64], zcr[64];
                    getBlock8(input_image, x_block, y_block, rgb, width, height);
                    
                    bus_write(VP_ADDR_DCT_BASE + REG_DATA_IN, (unsigned char*)rgb, sizeof(rgb));

                    unsigned int start_cmd = 1;
                    bus_write(VP_ADDR_DCT_BASE + REG_CTRL, (unsigned char*)&start_cmd, 4);

                    unsigned int status = 0;
                    do {
                        bus_read(VP_ADDR_DCT_BASE + REG_STATUS, (unsigned char*)&status, 4);
                        wait(1, SC_NS);
                    } while (status == 0);

                    unsigned char* rx_ptr = new unsigned char[sizeof(yq) + sizeof(cbq) + sizeof(crq)];
                    bus_read(VP_ADDR_DCT_BASE + REG_DATA_OUT, rx_ptr, sizeof(yq) + sizeof(cbq) + sizeof(crq));
                    
                    memcpy(yq, rx_ptr, sizeof(yq));
                    memcpy(cbq, rx_ptr + sizeof(yq), sizeof(cbq));
                    memcpy(crq, rx_ptr + sizeof(yq) + sizeof(cbq), sizeof(crq));
                    delete[] rx_ptr;

                    zigZag(yq, zy); zigZag(cbq, zcb); zigZag(crq, zcr);
                    collectFrequencies(zy, 0, &prev_dc_collect[0]);
                    collectFrequencies(zcb, 1, &prev_dc_collect[1]);
                    collectFrequencies(zcr, 2, &prev_dc_collect[2]);
                }
            }

            for (int i = 0; i < 3; ++i) {
                dc_huffman_trees[i] = buildHuffmanTree(dc_frequencies[i], DC_HUFF_MAX_CATEGORY + 1);
                ac_huffman_trees[i] = buildHuffmanTree(ac_frequencies[i], 256);
                generateHuffmanCodes(dc_huffman_trees[i], dc_huffman_codes[i], 0, 0);
                generateHuffmanCodes(ac_huffman_trees[i], ac_huffman_codes[i], 0, 0);
            }

            FILE* f = fopen(output_filename, "wb"); 
            Bitstream* bs = createBitstream(f, 1); 
            write_simplified_jpeg_header(bs, width, height);
            
            huff_proc.hw_bs = bs;
            huff_proc.prev_dc[0] = 0; huff_proc.prev_dc[1] = 0; huff_proc.prev_dc[2] = 0;
            
            for (unsigned int y_block = 0; y_block < height; y_block += N) {
                for (unsigned int x_block = 0; x_block < width; x_block += N) {
                    dct_data_t rgb[N][N][3], yq[N][N], cbq[N][N], crq[N][N];
                    zigzag_t zy[64], zcb[64], zcr[64];
                    getBlock8(input_image, x_block, y_block, rgb, width, height);
                    
                    bus_write(VP_ADDR_DCT_BASE + REG_DATA_IN, (unsigned char*)rgb, sizeof(rgb));
                    unsigned int dct_start = 1;
                    bus_write(VP_ADDR_DCT_BASE + REG_CTRL, (unsigned char*)&dct_start, 4);
                    unsigned int dct_status = 0;
                    do {
                        bus_read(VP_ADDR_DCT_BASE + REG_STATUS, (unsigned char*)&dct_status, 4);
                        wait(1, SC_NS);
                    } while (dct_status == 0);
                    unsigned char* rx_dct = new unsigned char[sizeof(yq) + sizeof(cbq) + sizeof(crq)];
                    bus_read(VP_ADDR_DCT_BASE + REG_DATA_OUT, rx_dct, sizeof(yq) + sizeof(cbq) + sizeof(crq));
                    memcpy(yq, rx_dct, sizeof(yq));
                    memcpy(cbq, rx_dct + sizeof(yq), sizeof(cbq));
                    memcpy(crq, rx_dct + sizeof(yq) + sizeof(cbq), sizeof(crq));
                    delete[] rx_dct;

                    zigZag(yq, zy); zigZag(cbq, zcb); zigZag(crq, zcr);
                    
                    unsigned char* tx_huff = new unsigned char[sizeof(zy) + sizeof(zcb) + sizeof(zcr)];
                    memcpy(tx_huff, zy, sizeof(zy));
                    memcpy(tx_huff + sizeof(zy), zcb, sizeof(zcb));
                    memcpy(tx_huff + sizeof(zy) + sizeof(zcb), zcr, sizeof(zcr));
                    
                    bus_write(VP_ADDR_HUFF_BASE + REG_DATA_IN, tx_huff, sizeof(zy) + sizeof(zcb) + sizeof(zcr));
                    delete[] tx_huff;

                    unsigned int huff_start = 1;
                    bus_write(VP_ADDR_HUFF_BASE + REG_CTRL, (unsigned char*)&huff_start, 4);

                    unsigned int huff_status = 0;
                    do {
                        bus_read(VP_ADDR_HUFF_BASE + REG_STATUS, (unsigned char*)&huff_status, 4);
                        wait(1, SC_NS);
                    } while (huff_status == 0);

                    unsigned int huff_len = 0;
                    bus_read(VP_ADDR_HUFF_BASE + REG_LENGTH, (unsigned char*)&huff_len, 4);

                    unsigned char* rx_huff = new unsigned char[huff_len];
                    bus_read(VP_ADDR_HUFF_BASE + REG_DATA_OUT, rx_huff, huff_len);
                    delete[] rx_huff;

                }
            }
            flushBitstream(bs); closeBitstream(bs); fclose(f);
            freeImage(input_image, width, height);
            
            long inSize = getFileSize(input_filename);
            long outSize = getFileSize(output_filename);

            int bits_dct = max_dct_val > 0 ? ceil(log2(max_dct_val)) + 1 : 1; 
            int bits_quant = max_quant_val > 0 ? ceil(log2(max_quant_val)) + 1 : 1;

            cout << "\n==========================================" << endl;
            cout << "REZULTAT BITSKE ANALIZE:" << endl;
            cout << "Pracenje opsega vrednosti tokom simulacije:" << endl;
            cout << " - Max abs vrednost posle DCT: " << max_dct_val << " -> Minimalna sirina registra: " << bits_dct << " bita" << endl;
            cout << " - Max abs vrednost posle Kvantizacije: " << max_quant_val << " -> Minimalna sirina registra: " << bits_quant << " bita" << endl;
          
            cout << "\n==========================================" << endl;
            cout << "Kompresija je zavrsena." << endl;
            cout << "Originalna velicina: " << inSize << " bajtova" << endl;
            cout << "Kompresovano: " << outSize << " bajtova" << endl;
            double procenat = (1.0 - (double)outSize / (double)inSize) * 100.0;
            cout << "Stepen kompresije: " << fixed << setprecision(2) << procenat << " %" << endl;
            cout << "FINALNO VREME SIMULACIJE: " << sc_time_stamp() << endl;
            cout << "==========================================" << endl;

            } else if (strcmp(argv[1], "-d") == 0) {
            cout << "\n==========================================" << endl;
            cout << "POCETAK DEKOMPRESIJE" << endl;
            cout << "==========================================" << endl;

            FILE* f = fopen(input_filename, "rb");
            Bitstream* bs = createBitstream(f, 0);
            unsigned int width, height;
            read_simplified_jpeg_header(bs, &width, &height);
            image_t output_image = allocateImage(width, height);
            
            dct_data_t prev_dc_decode[3] = {0, 0, 0};
            for (unsigned int y_block = 0; y_block < height; y_block += N) {
                for (unsigned int x_block = 0; x_block < width; x_block += N) {
                    zigzag_t zy[64], zcb[64], zcr[64];
                    dct_data_t yq[N][N], cbq[N][N], crq[N][N], rgb[N][N][3];
                    
                    huff_proc.decode_block(bs, zy, 0, dc_huffman_trees[0], ac_huffman_trees[0], &prev_dc_decode[0]);
                    huff_proc.decode_block(bs, zcb, 1, dc_huffman_trees[1], ac_huffman_trees[1], &prev_dc_decode[1]);
                    huff_proc.decode_block(bs, zcr, 2, dc_huffman_trees[2], ac_huffman_trees[2], &prev_dc_decode[2]);
                    
                    deZigZag(yq, zy); deZigZag(cbq, zcb); deZigZag(crq, zcr);
                    
                    dct_proc.deprocess_block(yq, cbq, crq, rgb, QUANT_TABLE_LUMA, QUANT_TABLE_CHROMA);

                    setBlock8(output_image, x_block, y_block, rgb, width, height);
                    
                    wait(2500, SC_NS);
                }
            }
            writeBMP(output_filename, output_image, width, height);
            freeImage(output_image, width, height);
            closeBitstream(bs); fclose(f);
            
            long inSize = getFileSize(input_filename);
            long outSize = getFileSize(output_filename);

            int bits_huff_decode = max_huff_decode_val > 0 ? ceil(log2(max_huff_decode_val)) + 1 : 1; 
            int bits_idct = max_idct_val > 0 ? ceil(log2(max_idct_val)) + 1 : 1;

            cout << "\n==========================================" << endl;
            cout << "[REZULTAT BITSKE ANALIZE ZA DEKOMPRESIJU]" << endl;
            cout << "Pracenje opsega vrednosti u inverznoj putanji:" << endl;
            cout << " - Max abs vrednost iz bitstream-a: " << max_huff_decode_val << " -> Minimalna sirina registra: " << bits_huff_decode << " bita" << endl;
            cout << " - Max abs vrednost u IDCT procesu: " << max_idct_val << " -> Minimalna sirina registra: " << bits_idct << " bita" << endl;
            cout << "==========================================" << endl;
            
            cout << "\n==========================================" << endl;
            cout << "Dekompresija je zavrsena." << endl;
            cout << "Ucitani bitstream: " << inSize << " bajtova" << endl;
            cout << "Rekonstruisana slika: " << outSize << " bajtova" << endl;
            cout << "FINALNO VREME SIMULACIJE: " << sc_time_stamp() << endl;
            
            double vreme_s = sc_time_stamp().to_seconds();
            if (vreme_s > 0) {
                double fps = 1.0 / vreme_s;
                cout << "Performanse sistema: " << fixed << setprecision(2) << fps << " FPS (slika po sekundi) " << endl;
            }
            cout << "==========================================" << endl;
        }
            
        
        for (int i = 0; i < 3; ++i) {
            if (dc_huffman_trees[i]) freeHuffmanTree(dc_huffman_trees[i]);
            if (ac_huffman_trees[i]) freeHuffmanTree(ac_huffman_trees[i]);
        }
        
        sc_stop();
    }
};

int sc_main(int argc, char* argv[]) {
    Testbench tb("tb", argc, argv);
    Interconnect bus("bus");

    tb.cpu_socket.bind(bus.cpu_socket);
    bus.dct_socket.bind(tb.dct_proc.socket);
    
    bus.huffman_socket.bind(tb.huff_proc.socket);

    sc_start(); 
    
    return 0;
}
