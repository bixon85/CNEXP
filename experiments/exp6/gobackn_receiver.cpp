#include <iostream>
#include <cstdlib>
#include <ctime>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

struct Packet {
    int seq;
    char payload[128];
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
    addr.sin_port = htons(8006);

    if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("Bind error");
        close(sock);
        return 1;
    }

    cout << "[Receiver] Go-Back-N listening on UDP port 8006...\n";
    int expected = 0;

    while (true) {
        Packet pkt{};
        socklen_t len = sizeof(cli);
        ssize_t n = recvfrom(sock, &pkt, sizeof(pkt), 0,
                             reinterpret_cast<sockaddr*>(&cli), &len);
        if (n <= 0) continue;
        if (pkt.seq == -1) {
            cout << "[Receiver] End of transmission.\n";
            break;
        }

        // Simulate occasional packet loss (20% chance)
        if (rand() % 5 == 0) {
            cout << "[Receiver] Simulated drop of seq=" << pkt.seq << "\n";
            continue;
        }

        if (pkt.seq == expected) {
            cout << "[Receiver] Accepted in-order seq=" << pkt.seq
                 << " (" << pkt.payload << ")\n";
            expected++;
        } else {
            cout << "[Receiver] Out-of-order seq=" << pkt.seq
                 << " discarded (expected " << expected << ")\n";
        }

        int ack = expected - 1;
        sendto(sock, &ack, sizeof(ack), 0,
               reinterpret_cast<sockaddr*>(&cli), len);
        cout << "[Receiver] Sent cumulative ACK=" << ack << "\n";
    }

    close(sock);
    return 0;
}
