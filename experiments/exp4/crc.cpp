#include <iostream>
#include <string>

using namespace std;

string xorStrings(const string& a, const string& b) {
    string res;
    for (size_t i = 1; i < b.size(); i++) {
        res += (a[i] == b[i]) ? '0' : '1';
    }
    return res;
}

string mod2Division(const string& dividend, const string& divisor) {
    size_t pick = divisor.size();
    string tmp = dividend.substr(0, pick);
    size_t n = dividend.size();

    while (pick < n) {
        if (tmp[0] == '1') {
            tmp = xorStrings(divisor, tmp) + dividend[pick];
        } else {
            tmp = xorStrings(string(divisor.size(), '0'), tmp) + dividend[pick];
        }
        pick++;
    }

    if (tmp[0] == '1') {
        tmp = xorStrings(divisor, tmp);
    } else {
        tmp = xorStrings(string(divisor.size(), '0'), tmp);
    }
    return tmp;
}

int main() {
    string data, generator;
    cout << "Enter binary data: ";
    cin >> data;
    cout << "Enter generator polynomial (binary, e.g. 1011): ";
    cin >> generator;

    string appended = data + string(generator.size() - 1, '0');
    string remainder = mod2Division(appended, generator);
    string codeword = data + remainder;

    cout << "\nCRC Remainder:        " << remainder << "\n";
    cout << "Transmitted Codeword: " << codeword << "\n";

    int pos;
    cout << "Enter bit position (1-" << codeword.size() << ") to flip for error test (0 for none): ";
    cin >> pos;

    string received = codeword;
    if (pos >= 1 && pos <= static_cast<int>(received.size())) {
        received[pos - 1] = (received[pos - 1] == '0') ? '1' : '0';
    }

    cout << "Received Codeword:    " << received << "\n";
    string checkRem = mod2Division(received, generator);
    cout << "Syndrome (Remainder): " << checkRem << "\n";

    bool hasError = checkRem.find('1') != string::npos;
    if (hasError) {
        cout << "Result: Error detected in received frame!\n";
    } else {
        cout << "Result: No error detected. Frame accepted.\n";
    }
    return 0;
}
