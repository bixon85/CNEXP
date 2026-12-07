#include <iostream>
#include <sstream>
#include <string>
#include <cstdint>
#include <cmath>

using namespace std;

uint32_t ipToUint(const string& ip) {
    istringstream iss(ip);
    uint32_t a, b, c, d;
    char dot;
    iss >> a >> dot >> b >> dot >> c >> dot >> d;
    return (a << 24) | (b << 16) | (c << 8) | d;
}

string uintToIp(uint32_t val) {
    return to_string((val >> 24) & 0xFF) + "." +
           to_string((val >> 16) & 0xFF) + "." +
           to_string((val >> 8) & 0xFF) + "." +
           to_string(val & 0xFF);
}

int main() {
    string ipStr;
    int prefix, numSubnets;

    cout << "Enter base IPv4 address (e.g. 192.168.10.0): ";
    cin >> ipStr;
    cout << "Enter CIDR prefix length (e.g. 24): ";
    cin >> prefix;
    cout << "Enter number of subnets to create: ";
    cin >> numSubnets;

    int borrowedBits = 0;
    while ((1 << borrowedBits) < numSubnets) borrowedBits++;

    int newPrefix = prefix + borrowedBits;
    if (newPrefix > 30) {
        cerr << "Not enough host bits for " << numSubnets << " subnets.\n";
        return 1;
    }

    uint32_t mask = (newPrefix == 0) ? 0 : (~0U << (32 - newPrefix));
    uint32_t baseNetwork = ipToUint(ipStr) & (~0U << (32 - prefix));
    uint32_t subnetSize = 1U << (32 - newPrefix);

    cout << "\nNew Prefix: /" << newPrefix << "\n";
    cout << "Subnet Mask: " << uintToIp(mask) << "\n";
    cout << "Usable Hosts per Subnet: " << (subnetSize - 2) << "\n\n";

    for (int i = 0; i < numSubnets; i++) {
        uint32_t net = baseNetwork + i * subnetSize;
        uint32_t bcast = net + subnetSize - 1;
        cout << "Subnet " << i + 1 << ":\n";
        cout << "  Network:   " << uintToIp(net) << "/" << newPrefix << "\n";
        cout << "  Host Range:" << uintToIp(net + 1) << " - " << uintToIp(bcast - 1) << "\n";
        cout << "  Broadcast: " << uintToIp(bcast) << "\n";
    }

    // Test whether two IPs belong to the same subnet
    string ip1, ip2;
    cout << "\nTest two IPs under mask " << uintToIp(mask) << ":\n";
    cout << "Enter IP 1: ";
    cin >> ip1;
    cout << "Enter IP 2: ";
    cin >> ip2;

    if ((ipToUint(ip1) & mask) == (ipToUint(ip2) & mask)) {
        cout << "Result: Both IPs belong to the SAME subnet (" << uintToIp(ipToUint(ip1) & mask) << ").\n";
    } else {
        cout << "Result: IPs belong to DIFFERENT subnets.\n";
    }
    return 0;
}
