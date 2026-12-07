#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <cstdint>

using namespace std;

#pragma pack(push, 1)
struct PcapHdr {
    uint32_t magic;
    uint16_t vMajor;
    uint16_t vMinor;
    int32_t  tz;
    uint32_t sigfigs;
    uint32_t snaplen;
    uint32_t linkType;
};

struct PktHdr {
    uint32_t tsSec;
    uint32_t tsUsec;
    uint32_t inclLen;
    uint32_t origLen;
};

struct EthHdr {
    uint8_t  dst[6];
    uint8_t  src[6];
    uint16_t type;
};

struct IpHdr {
    uint8_t  verIhl;
    uint8_t  tos;
    uint16_t len;
    uint16_t id;
    uint16_t frag;
    uint8_t  ttl;
    uint8_t  proto;
    uint16_t csum;
    uint8_t  src[4];
    uint8_t  dst[4];
};
#pragma pack(pop)

uint16_t ntohs16(uint16_t v) { return static_cast<uint16_t>((v << 8) | (v >> 8)); }

int main() {
    string path;
    cout << "Enter wired capture (.pcap) file path: ";
    cin >> path;

    ifstream in(path, ios::binary);
    if (!in) {
        cerr << "Error opening capture file.\n";
        return 1;
    }

    PcapHdr gh{};
    in.read(reinterpret_cast<char*>(&gh), sizeof(gh));

    int ethCount = 0, ipCount = 0, tcpCount = 0, udpCount = 0;
    PktHdr ph{};
    while (in.read(reinterpret_cast<char*>(&ph), sizeof(ph))) {
        vector<uint8_t> pkt(ph.inclLen);
        in.read(reinterpret_cast<char*>(pkt.data()), ph.inclLen);
        if (pkt.size() < sizeof(EthHdr)) continue;

        ethCount++;
        const auto* eth = reinterpret_cast<const EthHdr*>(pkt.data());
        uint16_t eType = ntohs16(eth->type);

        if (eType == 0x0800 && pkt.size() >= sizeof(EthHdr) + sizeof(IpHdr)) {
            ipCount++;
            const auto* ip = reinterpret_cast<const IpHdr*>(pkt.data() + sizeof(EthHdr));
            uint8_t ihl = (ip->verIhl & 0x0F) * 4;
            size_t l4 = sizeof(EthHdr) + ihl;

            if (ip->proto == 6 && pkt.size() >= l4 + 20) {
                tcpCount++;
                uint16_t sp = ntohs16(*reinterpret_cast<const uint16_t*>(pkt.data() + l4));
                uint16_t dp = ntohs16(*reinterpret_cast<const uint16_t*>(pkt.data() + l4 + 2));
                cout << "[TCP] " << static_cast<int>(ip->src[0]) << "." << static_cast<int>(ip->src[1])
                     << "." << static_cast<int>(ip->src[2]) << "." << static_cast<int>(ip->src[3])
                     << ":" << sp << " -> "
                     << static_cast<int>(ip->dst[0]) << "." << static_cast<int>(ip->dst[1])
                     << "." << static_cast<int>(ip->dst[2]) << "." << static_cast<int>(ip->dst[3])
                     << ":" << dp << "\n";
            } else if (ip->proto == 17 && pkt.size() >= l4 + 8) {
                udpCount++;
                uint16_t sp = ntohs16(*reinterpret_cast<const uint16_t*>(pkt.data() + l4));
                uint16_t dp = ntohs16(*reinterpret_cast<const uint16_t*>(pkt.data() + l4 + 2));
                cout << "[UDP] " << static_cast<int>(ip->src[0]) << "." << static_cast<int>(ip->src[1])
                     << "." << static_cast<int>(ip->src[2]) << "." << static_cast<int>(ip->src[3])
                     << ":" << sp << " -> "
                     << static_cast<int>(ip->dst[0]) << "." << static_cast<int>(ip->dst[1])
                     << "." << static_cast<int>(ip->dst[2]) << "." << static_cast<int>(ip->dst[3])
                     << ":" << dp << "\n";
            }
        }
    }

    cout << "\n--- Wired Capture Summary ---\n"
         << "Ethernet Frames : " << ethCount << "\n"
         << "IPv4 Packets    : " << ipCount << "\n"
         << "TCP Segments    : " << tcpCount << "\n"
         << "UDP Datagrams   : " << udpCount << "\n";
    return 0;
}
