#include <iostream>
#include <vector>
#include <string>
#include <cmath>

using namespace std;

// Encode a 7-bit or 8-bit data word into Hamming code (1-indexed)
vector<int> encodeHamming(const vector<int>& data) {
    int m = static_cast<int>(data.size());
    int r = 0;
    while ((1 << r) < (m + r + 1)) r++;

    int total = m + r;
    vector<int> code(total + 1, 0);

    // Place data bits in non-power-of-two positions
    int j = 0;
    for (int i = 1; i <= total; i++) {
        if ((i & (i - 1)) != 0) {
            code[i] = data[j++];
        }
    }

    // Calculate even parity bits at powers of 2
    for (int p = 0; p < r; p++) {
        int pos = 1 << p;
        int parity = 0;
        for (int i = 1; i <= total; i++) {
            if (i & pos) parity ^= code[i];
        }
        code[pos] = parity;
    }
    return code;
}

// Detect and correct single-bit error in Hamming codeword
int decodeHamming(vector<int>& code) {
    int total = static_cast<int>(code.size()) - 1;
    int r = 0;
    while ((1 << r) <= total) r++;

    int errorPos = 0;
    for (int p = 0; p < r; p++) {
        int pos = 1 << p;
        int parity = 0;
        for (int i = 1; i <= total; i++) {
            if (i & pos) parity ^= code[i];
        }
        if (parity != 0) errorPos += pos;
    }

    if (errorPos > 0 && errorPos <= total) {
        code[errorPos] ^= 1;
    }
    return errorPos;
}

vector<int> charToBits(unsigned char ch, int width) {
    vector<int> bits(width);
    for (int i = width - 1; i >= 0; i--) {
        bits[width - 1 - i] = (ch >> i) & 1;
    }
    return bits;
}

unsigned char bitsToChar(const vector<int>& code, int width) {
    vector<int> data;
    for (int i = 1; i < static_cast<int>(code.size()); i++) {
        if ((i & (i - 1)) != 0) data.push_back(code[i]);
    }
    unsigned char ch = 0;
    for (int i = 0; i < width; i++) {
        ch = static_cast<unsigned char>((ch << 1) | data[i]);
    }
    return ch;
}

int main() {
    string text;
    int bitWidth;
    cout << "Enter ASCII string: ";
    getline(cin, text);
    cout << "Enter ASCII bit width (7 or 8): ";
    cin >> bitWidth;

    if (bitWidth != 7 && bitWidth != 8) {
        cerr << "Bit width must be 7 or 8.\n";
        return 1;
    }

    for (size_t idx = 0; idx < text.size(); idx++) {
        unsigned char ch = static_cast<unsigned char>(text[idx]);
        vector<int> data = charToBits(ch, bitWidth);
        vector<int> encoded = encodeHamming(data);

        cout << "\nCharacter '" << ch << "' (ASCII " << static_cast<int>(ch) << ")\n";
        cout << "Encoded Hamming Code: ";
        for (size_t i = 1; i < encoded.size(); i++) cout << encoded[i];
        cout << "\n";

        int errBit;
        cout << "Enter bit position to flip (1-" << encoded.size() - 1 << ", 0 for no error): ";
        cin >> errBit;
        if (errBit >= 1 && errBit < static_cast<int>(encoded.size())) {
            encoded[errBit] ^= 1;
        }

        cout << "Received Codeword:    ";
        for (size_t i = 1; i < encoded.size(); i++) cout << encoded[i];
        cout << "\n";

        int detected = decodeHamming(encoded);
        if (detected == 0) {
            cout << "No error detected.\n";
        } else {
            cout << "Error detected and corrected at bit position: " << detected << "\n";
        }
        cout << "Corrected Codeword:   ";
        for (size_t i = 1; i < encoded.size(); i++) cout << encoded[i];
        cout << "\nDecoded Character:    '" << bitsToChar(encoded, bitWidth) << "'\n";
    }
    return 0;
}
