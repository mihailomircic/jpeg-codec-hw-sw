#include <iostream>
#include "C:/Users/PC/Desktop/faks/esl/HLS/hw_dct.hpp"

using namespace std;

int main() {

    dct_data_t test_in[64];
    dct_data_t test_out[64];

    cout << "--- POKRETANJE DCT TESTBENCH-a ---" << endl;

    cout << "\nUlazni blok piksela (siftovan za -128):" << endl;
    for (int i = 0; i < 64; i++) {
        test_in[i] = (i % 8) * 10 - 50;
        if (i % 8 == 0 && i != 0) cout << endl;
        cout << test_in[i] << "\t";
    }
    cout << endl << "-----------------------------------" << endl;

    jpeg_dct_hw(test_in, test_out);

    cout << "\nIzlazni blok (DCT koeficijenti):" << endl;
    for (int i = 0; i < 64; i++) {
        if (i % 8 == 0 && i != 0) cout << endl;
        cout << test_out[i] << "\t";
    }
    cout << endl << "-----------------------------------" << endl;

    return 0;
}



