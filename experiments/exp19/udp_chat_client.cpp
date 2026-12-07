#include <iostream>
#include <thread>
#include <string>
#include <atomic>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

atomic<bool> running{true};

void recvThreadFn(int sock) {
    char buf[1024];
    sockaddr_in peer{};
    socklen_t len = sizeof(peer);
    while (running) {
        ssize_t n = recvfrom(sock, buf, sizeof(buf) - 1, 0,
                             reinterpret_cast<sockaddr*>(&peer), &len);
        if (n <= 0) break;
        buf[n] = '\0';
        char ip[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        cout << "\n[" << ip << ":" << ntohs(peer.sin_port) << "] " << buf << "\n> " << flush;
    }
}

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket failed");
        return 1;
    }

    sockaddr_in localAddr{}, peerAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_addr.s_addr = INADDR_ANY;
    localAddr.sin_port = htons(8020);

    if (bind(sock, reinterpret_cast<sockaddr*>(&localAddr), sizeof(localAddr)) < 0) {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(8019);
    inet_pton(AF_INET, "127.0.0.1", &peerAddr.sin_addr);

    cout << "[UDP Chat Peer B] Listening on 8020, sending to 8019. Type 'exit' to quit.\n";
    thread rx(recvThreadFn, sock);

    string msg;
    while (running) {
        cout << "> ";
        if (!getline(cin, msg) || msg == "exit") {
            running = false;
            break;
        }
        sendto(sock, msg.c_str(), msg.size(), 0,
               reinterpret_cast<sockaddr*>(&peerAddr), sizeof(peerAddr));
    }

    shutdown(sock, SHUT_RDWR);
    close(sock);
    if (rx.joinable()) rx.join();
    return 0;
}
