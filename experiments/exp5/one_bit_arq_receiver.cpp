#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

struct Frame {
    int seq;
    char data[256];
};

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    sockaddr_in servAddr{}, cliAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = INADDR_ANY;
    servAddr.sin_port = htons(8005);

    if (bind(sock, reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr)) < 0) {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    cout << "[Receiver] Listening on UDP port 8005 (One-Bit ARQ)...\n";
    int expectedSeq = 0;

    while (true) {
        Frame frame{};
        socklen_t len = sizeof(cliAddr);
        ssize_t n = recvfrom(sock, &frame, sizeof(frame), 0,
                             reinterpret_cast<sockaddr*>(&cliAddr), &len);
        if (n <= 0) continue;
        if (frame.seq == -1) {
            cout << "[Receiver] Transmission completed.\n";
            break;
        }

        if (frame.seq == expectedSeq) {
            cout << "[Receiver] Accepted seq=" << frame.seq
                 << " data=\"" << frame.data << "\"\n";
            expectedSeq = 1 - expectedSeq;
        } else {
            cout << "[Receiver] Duplicate frame seq=" << frame.seq
                 << " discarded.\n";
        }

        sendto(sock, &expectedSeq, sizeof(expectedSeq), 0,
               reinterpret_cast<sockaddr*>(&cliAddr), len);
        cout << "[Receiver] Sent ACK=" << expectedSeq << "\n";
    }

    close(sock);
    return 0;
}
