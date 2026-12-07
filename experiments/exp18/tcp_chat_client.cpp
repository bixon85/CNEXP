#include <iostream>
#include <thread>
#include <string>
#include <atomic>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

atomic<bool> running{true};

void receiveLoop(int sock) {
    char buf[1024];
    while (running) {
        ssize_t n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            running = false;
            break;
        }
        buf[n] = '\0';
        cout << "\n" << buf << "\n> " << flush;
    }
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(8018);
    inet_pton(AF_INET, "127.0.0.1", &servAddr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr)) < 0) {
        perror("Connect failed");
        return 1;
    }

    cout << "Connected to TCP Chat Server. Type messages (or 'exit'):\n";
    thread recvThread(receiveLoop, sock);

    string msg;
    while (running) {
        cout << "> ";
        if (!getline(cin, msg) || msg == "exit") {
            running = false;
            break;
        }
        send(sock, msg.c_str(), msg.size(), 0);
    }

    shutdown(sock, SHUT_RDWR);
    close(sock);
    if (recvThread.joinable()) recvThread.join();
    return 0;
}
