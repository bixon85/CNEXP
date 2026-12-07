#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

struct Packet {
    int type;
    int seq;
    char payload[128];
};

struct AckMsg {
    int type; // 1 = ACK, 2 = NAK
    int seq;
};

int main() {
    srand(static_cast<unsigned>(time(nullptr)));
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket error");
        return 1;
    }

    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8007);

    if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    cout << "[Receiver] Selective Repeat listening on UDP port 8007...\n";
    const int MAX_FRAMES = 1024;
    vector<bool> received(MAX_FRAMES, false);
    vector<string> buffer(MAX_FRAMES);
    int rcvBase = 0;

    while (true) {
        Packet pkt{};
        socklen_t len = sizeof(cli);
        ssize_t n = recvfrom(sock, &pkt, sizeof(pkt), 0,
                             reinterpret_cast<sockaddr*>(&cli), &len);
        if (n <= 0) continue;
        if (pkt.type == -1) {
            cout << "[Receiver] Transmission completed.\n";
            break;
        }

        // Simulate 20% packet corruption/loss
        if (rand() % 5 == 0) {
            cout << "[Receiver] Simulated loss/corruption for seq=" << pkt.seq << ", sending NAK\n";
            AckMsg nak{2, pkt.seq};
            sendto(sock, &nak, sizeof(nak), 0, reinterpret_cast<sockaddr*>(&cli), len);
            continue;
        }

        if (pkt.seq >= 0 && pkt.seq < MAX_FRAMES) {
            if (!received[pkt.seq]) {
                received[pkt.seq] = true;
                buffer[pkt.seq] = pkt.payload;
                cout << "[Receiver] Buffered seq=" << pkt.seq << " (" << pkt.payload << ")\n";
            }
            AckMsg ack{1, pkt.seq};
            sendto(sock, &ack, sizeof(ack), 0, reinterpret_cast<sockaddr*>(&cli), len);
            cout << "[Receiver] Sent ACK=" << pkt.seq << "\n";

            while (rcvBase < MAX_FRAMES && received[rcvBase]) {
                cout << "[Receiver] Delivered in-order seq=" << rcvBase << " -> " << buffer[rcvBase] << "\n";
                rcvBase++;
            }
        }
    }

    close(sock);
    return 0;
}
