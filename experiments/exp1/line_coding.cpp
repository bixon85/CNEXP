#include <iostream>
#include <string>
#include <vector>

using namespace std;

void printSignal(const string& name, const vector<string>& levels) {
    cout << "\n" << name << ":\n  ";
    for (const auto& lvl : levels) {
        cout << lvl << " ";
    }
    cout << "\n";
}

// a. Unipolar NRZ: 1 -> +V, 0 -> 0
void unipolarNRZ(const string& bits) {
    vector<string> out;
    for (char b : bits) {
        out.push_back(b == '1' ? "+V" : " 0");
    }
    printSignal("Unipolar NRZ", out);
}

// b1. Polar NRZ-L: 1 -> +V, 0 -> -V
void polarNRZ(const string& bits) {
    vector<string> out;
    for (char b : bits) {
        out.push_back(b == '1' ? "+V" : "-V");
    }
    printSignal("Polar NRZ-L", out);
}

// b2. Polar NRZ-I (Inverted): 1 -> invert level, 0 -> no change
void nrzInverted(const string& bits) {
    vector<string> out;
    int level = 1; // initial level +V
    for (char b : bits) {
        if (b == '1') level = -level;
        out.push_back(level > 0 ? "+V" : "-V");
    }
    printSignal("NRZ Inverted (NRZ-I)", out);
}

// b3. Bipolar AMI: 0 -> 0, 1 -> alternating +V / -V
void bipolarAMI(const string& bits) {
    vector<string> out;
    int nextOne = 1;
    for (char b : bits) {
        if (b == '0') {
            out.push_back(" 0");
        } else {
            out.push_back(nextOne > 0 ? "+V" : "-V");
            nextOne = -nextOne;
        }
    }
    printSignal("Bipolar (AMI)", out);
}

// c1. Manchester (IEEE 802.3): 0 -> +V to -V, 1 -> -V to +V
void manchester(const string& bits) {
    vector<string> out;
    for (char b : bits) {
        if (b == '0') out.push_back("+V,-V");
        else          out.push_back("-V,+V");
    }
    printSignal("Manchester Encoding", out);
}

// c2. Differential Manchester:
// 0 -> transition at start of bit period, 1 -> no transition at start
// Always transitions in the middle of the bit period.
void differentialManchester(const string& bits) {
    vector<string> out;
    int prevSecondHalf = 1; // assume previous bit ended at +V
    for (char b : bits) {
        int firstHalf = (b == '0') ? -prevSecondHalf : prevSecondHalf;
        int secondHalf = -firstHalf; // mid-bit transition
        string s = string(firstHalf > 0 ? "+V" : "-V") + "," +
                   string(secondHalf > 0 ? "+V" : "-V");
        out.push_back(s);
        prevSecondHalf = secondHalf;
    }
    printSignal("Differential Manchester Encoding", out);
}

int main() {
    string bits;
    cout << "Enter binary data stream (e.g. 10110010): ";
    cin >> bits;

    for (char c : bits) {
        if (c != '0' && c != '1') {
            cerr << "Invalid bit stream. Use only 0 and 1.\n";
            return 1;
        }
    }

    cout << "\nInput Bits: ";
    for (char b : bits) cout << " " << b << " ";
    cout << "\n";

    unipolarNRZ(bits);
    polarNRZ(bits);
    nrzInverted(bits);
    bipolarAMI(bits);
    manchester(bits);
    differentialManchester(bits);

    return 0;
}
