#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>

using namespace std;

struct Packet {
    int seq;
    char payload[128];
};

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket error");
        return 1;
    }

    timeval tv{2, 0};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(8006);
    inet_pton(AF_INET, "127.0.0.1", &dest.sin_addr);

    int totalPackets, windowSize;
    cout << "Enter total number of packets: ";
    cin >> totalPackets;
    cout << "Enter window size (N): ";
    cin >> windowSize;

    int base = 0;
    int nextSeq = 0;

    while (base < totalPackets) {
        while (nextSeq < base + windowSize && nextSeq < totalPackets) {
            Packet pkt{};
            pkt.seq = nextSeq;
            snprintf(pkt.payload, sizeof(pkt.payload), "Frame-%d", nextSeq);
            sendto(sock, &pkt, sizeof(pkt), 0,
                   reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
            cout << "[Sender] Sent packet seq=" << pkt.seq << "\n";
            nextSeq++;
        }

        int ack = -1;
        socklen_t len = sizeof(dest);
        ssize_t n = recvfrom(sock, &ack, sizeof(ack), 0,
                             reinterpret_cast<sockaddr*>(&dest), &len);
        if (n > 0) {
            cout << "[Sender] Received cumulative ACK=" << ack << "\n";
            if (ack >= base) {
                base = ack + 1;
            }
        } else {
            cout << "[Sender] Timeout! Go-Back-N retransmitting from seq=" << base << "\n";
            nextSeq = base;
        }
    }

    Packet fin{-1, "END"};
    sendto(sock, &fin, sizeof(fin), 0,
           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));

    close(sock);
    return 0;
}
