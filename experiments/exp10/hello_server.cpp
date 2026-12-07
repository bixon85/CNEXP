#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main() {
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        perror("Socket failed");
        return 1;
    }

    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8010);

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("Bind failed");
        close(serverFd);
        return 1;
    }

    listen(serverFd, 5);
    cout << "[TCP Server] Listening on port 8010...\n";

    sockaddr_in cliAddr{};
    socklen_t cliLen = sizeof(cliAddr);
    int clientFd = accept(serverFd, reinterpret_cast<sockaddr*>(&cliAddr), &cliLen);
    if (clientFd < 0) {
        perror("Accept failed");
        close(serverFd);
        return 1;
    }

    char buffer[1024] = {};
    ssize_t n = recv(clientFd, buffer, sizeof(buffer) - 1, 0);
    if (n > 0) {
        cout << "Client says: " << buffer << "\n";
    }

    const char* reply = "Hello from TCP Server!";
    send(clientFd, reply, strlen(reply), 0);
    cout << "Sent reply to client.\n";

    close(clientFd);
    close(serverFd);
    return 0;
}
