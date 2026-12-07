#include <iostream>
#include <vector>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>

using namespace std;

struct Packet {
    int type; // 0 = DATA, -1 = END
    int seq;
    char payload[128];
};

struct AckMsg {
    int type; // 1 = ACK, 2 = NAK
    int seq;
};

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket error");
        return 1;
    }

    timeval tv{1, 500000};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(8007);
    inet_pton(AF_INET, "127.0.0.1", &dest.sin_addr);

    int total, winSize;
    cout << "Enter total frames: ";
    cin >> total;
    cout << "Enter window size: ";
    cin >> winSize;

    vector<bool> acked(total, false);
    vector<bool> sent(total, false);
    int base = 0;

    while (base < total) {
        for (int i = base; i < base + winSize && i < total; i++) {
            if (!sent[i]) {
                Packet pkt{0, i, ""};
                snprintf(pkt.payload, sizeof(pkt.payload), "SR-Frame-%d", i);
                sendto(sock, &pkt, sizeof(pkt), 0,
                       reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
                cout << "[Sender] Sent frame seq=" << i << "\n";
                sent[i] = true;
            }
        }

        AckMsg msg{};
        socklen_t len = sizeof(dest);
        ssize_t n = recvfrom(sock, &msg, sizeof(msg), 0,
                             reinterpret_cast<sockaddr*>(&dest), &len);
        if (n > 0) {
            if (msg.type == 1 && msg.seq >= 0 && msg.seq < total) {
                cout << "[Sender] ACK received for seq=" << msg.seq << "\n";
                acked[msg.seq] = true;
                while (base < total && acked[base]) base++;
            } else if (msg.type == 2 && msg.seq >= 0 && msg.seq < total) {
                cout << "[Sender] NAK received for seq=" << msg.seq << " -> Resending\n";
                Packet pkt{0, msg.seq, ""};
                snprintf(pkt.payload, sizeof(pkt.payload), "SR-Frame-%d", msg.seq);
                sendto(sock, &pkt, sizeof(pkt), 0,
                       reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
            }
        } else {
            // Timeout: selectively retransmit unacked frames inside current window
            for (int i = base; i < base + winSize && i < total; i++) {
                if (!acked[i]) {
                    Packet pkt{0, i, ""};
                    snprintf(pkt.payload, sizeof(pkt.payload), "SR-Frame-%d", i);
                    sendto(sock, &pkt, sizeof(pkt), 0,
                           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
                    cout << "[Sender] Timeout retransmit seq=" << i << "\n";
                }
            }
        }
    }

    Packet fin{-1, -1, "END"};
    sendto(sock, &fin, sizeof(fin), 0,
           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
    close(sock);
    return 0;
}
