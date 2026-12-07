#include <iostream>
#include <fstream>
#include <string>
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

    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(8013);
    inet_pton(AF_INET, "127.0.0.1", &servAddr.sin_addr);

    string filepath;
    cout << "Enter file to send (script/text/audio/video): ";
    cin >> filepath;

    ifstream inFile(filepath, ios::binary);
    if (!inFile) {
        cerr << "Failed to open file: " << filepath << "\n";
        close(sock);
        return 1;
    }

    sendto(sock, filepath.c_str(), filepath.size() + 1, 0,
           reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr));

    int seq = 0;
    size_t totalBytes = 0;
    while (true) {
        FileChunk chunk{};
        inFile.read(chunk.data, sizeof(chunk.data));
        int count = static_cast<int>(inFile.gcount());
        if (count <= 0) break;

        chunk.seq = seq++;
        chunk.size = count;
        sendto(sock, &chunk, sizeof(chunk), 0,
               reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr));

        int ack = -1;
        socklen_t len = sizeof(servAddr);
        recvfrom(sock, &ack, sizeof(ack), 0,
                 reinterpret_cast<sockaddr*>(&servAddr), &len);
        totalBytes += static_cast<size_t>(count);
    }

    FileChunk eof{-1, -1, {}};
    sendto(sock, &eof, sizeof(eof), 0,
           reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr));

    cout << "Transferred '" << filepath << "' (" << totalBytes << " bytes in "
         << seq << " UDP packets).\n";
    inFile.close();
    close(sock);
    return 0;
}
