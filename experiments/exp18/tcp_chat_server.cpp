#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

vector<int> clients;
mutex clientsMtx;

void broadcast(const string& msg, int senderFd) {
    lock_guard<mutex> lock(clientsMtx);
    for (int fd : clients) {
        if (fd != senderFd) {
            send(fd, msg.c_str(), msg.size(), 0);
        }
    }
}

void handleClient(int clientFd) {
    char buf[1024];
    while (true) {
        ssize_t n = recv(clientFd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        buf[n] = '\0';
        string msg(buf);
        cout << "[Client " << clientFd << "] " << msg << "\n";
        broadcast("[Peer " + to_string(clientFd) + "]: " + msg, clientFd);
    }

    {
        lock_guard<mutex> lock(clientsMtx);
        clients.erase(remove(clients.begin(), clients.end(), clientFd), clients.end());
    }
    close(clientFd);
    cout << "[Server] Client " << clientFd << " disconnected.\n";
}

int main() {
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8018);

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("Bind failed");
        return 1;
    }
    listen(serverFd, 10);
    cout << "[TCP Multithreaded Chat Server] Listening on port 8018...\n";

    while (true) {
        int clientFd = accept(serverFd, nullptr, nullptr);
        if (clientFd < 0) continue;
        {
            lock_guard<mutex> lock(clientsMtx);
            clients.push_back(clientFd);
        }
        cout << "[Server] Client " << clientFd << " connected.\n";
        thread(handleClient, clientFd).detach();
    }

    close(serverFd);
    return 0;
}
