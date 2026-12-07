#include <iostream>
#include <fstream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main() {
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8011);

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("Bind failed");
        return 1;
    }
    listen(serverFd, 5);
    cout << "[TCP File Server] Waiting on port 8011...\n";

    int clientFd = accept(serverFd, nullptr, nullptr);
    char filename[256] = {};
    ssize_t fnLen = recv(clientFd, filename, sizeof(filename) - 1, 0);
    if (fnLen <= 0) {
        close(clientFd);
        close(serverFd);
        return 1;
    }

    string outName = string("received_") + filename;
    ofstream outFile(outName, ios::binary);
    char buffer[4096];
    ssize_t bytesRead;
    size_t totalBytes = 0;

    while ((bytesRead = recv(clientFd, buffer, sizeof(buffer), 0)) > 0) {
        outFile.write(buffer, bytesRead);
        totalBytes += static_cast<size_t>(bytesRead);
    }

    cout << "Received file '" << filename << "' (" << totalBytes
         << " bytes) saved as '" << outName << "'\n";

    outFile.close();
    close(clientFd);
    close(serverFd);
    return 0;
}
