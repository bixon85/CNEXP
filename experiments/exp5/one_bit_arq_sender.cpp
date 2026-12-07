#include <iostream>
#include <cstring>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>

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

    struct timeval tv{2, 0}; // 2-second timeout
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    sockaddr_in recvAddr{};
    recvAddr.sin_family = AF_INET;
    recvAddr.sin_port = htons(8005);
    inet_pton(AF_INET, "127.0.0.1", &recvAddr.sin_addr);

    int totalFrames;
    cout << "Enter number of frames to send: ";
    cin >> totalFrames;
    cin.ignore();

    int seq = 0;
    for (int i = 0; i < totalFrames; i++) {
        Frame frame{};
        frame.seq = seq;
        cout << "Enter payload for frame " << i + 1 << ": ";
        string msg;
        getline(cin, msg);
        strncpy(frame.data, msg.c_str(), sizeof(frame.data) - 1);

        while (true) {
            sendto(sock, &frame, sizeof(frame), 0,
                   reinterpret_cast<sockaddr*>(&recvAddr), sizeof(recvAddr));
            cout << "[Sender] Sent Frame seq=" << frame.seq << " data=\"" << frame.data << "\"\n";

            int ack = -1;
            socklen_t len = sizeof(recvAddr);
            ssize_t n = recvfrom(sock, &ack, sizeof(ack), 0,
                                 reinterpret_cast<sockaddr*>(&recvAddr), &len);
            if (n > 0 && ack == (1 - seq)) {
                cout << "[Sender] Received ACK=" << ack << "\n";
                seq = 1 - seq;
                break;
            }
            cout << "[Sender] Timeout/Invalid ACK. Retransmitting seq=" << seq << "...\n";
        }
    }

    Frame endFrame{-1, ""};
    sendto(sock, &endFrame, sizeof(endFrame), 0,
           reinterpret_cast<sockaddr*>(&recvAddr), sizeof(recvAddr));

    close(sock);
    return 0;
}
