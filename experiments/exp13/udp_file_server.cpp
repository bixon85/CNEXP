#include <iostream>
#include <fstream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

struct FileChunk {
    int seq;
    int size;
    char data[1024];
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
    servAddr.sin_port = htons(8013);

    if (bind(sock, reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr)) < 0) {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    cout << "[UDP File Server] Ready on port 8013 for Script/Text/Audio/Video files...\n";

    char filename[256] = {};
    socklen_t len = sizeof(cliAddr);
    recvfrom(sock, filename, sizeof(filename) - 1, 0,
             reinterpret_cast<sockaddr*>(&cliAddr), &len);

    string outName = string("udp_recv_") + filename;
    ofstream outFile(outName, ios::binary);
    size_t totalBytes = 0;

    while (true) {
        FileChunk chunk{};
        ssize_t n = recvfrom(sock, &chunk, sizeof(chunk), 0,
                             reinterpret_cast<sockaddr*>(&cliAddr), &len);
        if (n <= 0) continue;
        if (chunk.size == -1) break; // EOF marker

        outFile.write(chunk.data, chunk.size);
        totalBytes += static_cast<size_t>(chunk.size);

        sendto(sock, &chunk.seq, sizeof(chunk.seq), 0,
               reinterpret_cast<sockaddr*>(&cliAddr), len);
    }

    cout << "Received '" << filename << "' (" << totalBytes
         << " bytes) -> saved as '" << outName << "'\n";
    outFile.close();
    close(sock);
    return 0;
}
