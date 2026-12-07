#include <iostream>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(8013);
    inet_pton(AF_INET, "127.0.0.1", &servAddr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr)) < 0) {
        perror("Connect failed");
        return 1;
    }

    cout << "Connected to Trigonometry Server. Enter e.g. 'sin 30' or 'exit'.\n";
    string query;
    while (true) {
        cout << "> ";
        getline(cin, query);
        send(sock, query.c_str(), query.size(), 0);
        if (query == "exit") break;

        char buf[256] = {};
        ssize_t n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        cout << buf << "\n";
    }

    close(sock);
    return 0;
}
