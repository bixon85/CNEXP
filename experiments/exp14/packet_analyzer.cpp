#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <cstdint>

using namespace std;

#pragma pack(push, 1)
struct PcapGlobalHeader {
    uint32_t magic_number;
    uint16_t version_major;
    uint16_t version_minor;
    int32_t  thiszone;
    uint32_t sigfigs;
    uint32_t snaplen;
    uint32_t network;
};

struct PcapPacketHeader {
    uint32_t ts_sec;
    uint32_t ts_usec;
    uint32_t incl_len;
    uint32_t orig_len;
};

struct EthHeader {
    uint8_t  dstMac[6];
    uint8_t  srcMac[6];
    uint16_t etherType;
};

struct IPv4Header {
    uint8_t  verIhl;
    uint8_t  tos;
    uint16_t totalLen;
    uint16_t id;
    uint16_t flagsFrag;
    uint8_t  ttl;
    uint8_t  protocol;
    uint16_t checksum;
    uint8_t  srcIp[4];
    uint8_t  dstIp[4];
};

struct TcpHeader {
    uint16_t srcPort;
    uint16_t dstPort;
    uint32_t seqNum;
    uint32_t ackNum;
    uint8_t  dataOff;
    uint8_t  flags;
    uint16_t window;
    uint16_t checksum;
    uint16_t urgentPtr;
};

struct UdpHeader {
    uint16_t srcPort;
    uint16_t dstPort;
    uint16_t length;
    uint16_t checksum;
};
#pragma pack(pop)

uint16_t swap16(uint16_t v) { return static_cast<uint16_t>((v << 8) | (v >> 8)); }

void printMac(const uint8_t m[6]) {
    for (int i = 0; i < 6; i++) {
        cout << hex << setw(2) << setfill('0') << static_cast<int>(m[i]);
        if (i < 5) cout << ":";
    }
    cout << dec;
}

void printIp(const uint8_t ip[4]) {
    cout << static_cast<int>(ip[0]) << "." << static_cast<int>(ip[1]) << "."
         << static_cast<int>(ip[2]) << "." << static_cast<int>(ip[3]);
}

int main() {
    string filename;
    cout << "Enter .pcap file path: ";
    cin >> filename;

    ifstream file(filename, ios::binary);
    if (!file) {
        cerr << "Unable to open capture file.\n";
        return 1;
    }

    PcapGlobalHeader gh{};
    file.read(reinterpret_cast<char*>(&gh), sizeof(gh));

    int pktIndex = 0;
    PcapPacketHeader ph{};
    while (file.read(reinterpret_cast<char*>(&ph), sizeof(ph))) {
        vector<uint8_t> buf(ph.incl_len);
        file.read(reinterpret_cast<char*>(buf.data()), ph.incl_len);
        pktIndex++;

        if (buf.size() < sizeof(EthHeader)) continue;
        const auto* eth = reinterpret_cast<const EthHeader*>(buf.data());
        uint16_t etherType = swap16(eth->etherType);

        cout << "\n=== Packet #" << pktIndex << " (" << ph.orig_len << " bytes) ===\n";
        cout << "[Ethernet] Src MAC: "; printMac(eth->srcMac);
        cout << " -> Dst MAC: "; printMac(eth->dstMac);
        cout << " | EtherType: 0x" << hex << etherType << dec << "\n";

        if (etherType == 0x0800 && buf.size() >= sizeof(EthHeader) + sizeof(IPv4Header)) {
            const auto* ip = reinterpret_cast<const IPv4Header*>(buf.data() + sizeof(EthHeader));
            uint8_t ihl = (ip->verIhl & 0x0F) * 4;
            cout << "[IPv4]     Src IP: "; printIp(ip->srcIp);
            cout << " -> Dst IP: "; printIp(ip->dstIp);
            cout << " | TTL: " << static_cast<int>(ip->ttl)
                 << " | Total Len: " << swap16(ip->totalLen)
                 << " | Proto: " << static_cast<int>(ip->protocol) << "\n";

            size_t l4Offset = sizeof(EthHeader) + ihl;
            if (ip->protocol == 6 && buf.size() >= l4Offset + sizeof(TcpHeader)) {
                const auto* tcp = reinterpret_cast<const TcpHeader*>(buf.data() + l4Offset);
                cout << "[TCP]      Src Port: " << swap16(tcp->srcPort)
                     << " -> Dst Port: " << swap16(tcp->dstPort)
                     << " | Flags: 0x" << hex << static_cast<int>(tcp->flags) << dec
                     << " | Window: " << swap16(tcp->window) << "\n";
            } else if (ip->protocol == 17 && buf.size() >= l4Offset + sizeof(UdpHeader)) {
                const auto* udp = reinterpret_cast<const UdpHeader*>(buf.data() + l4Offset);
                cout << "[UDP]      Src Port: " << swap16(udp->srcPort)
                     << " -> Dst Port: " << swap16(udp->dstPort)
                     << " | Length: " << swap16(udp->length) << "\n";
            }
        }
    }

    return 0;
}
