#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(8011);
    inet_pton(AF_INET, "127.0.0.1", &servAddr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&servAddr), sizeof(servAddr)) < 0) {
        perror("Connect failed");
        return 1;
    }

    string filepath;
    cout << "Enter file path to send: ";
    cin >> filepath;

    ifstream inFile(filepath, ios::binary);
    if (!inFile) {
        cerr << "Cannot open file: " << filepath << "\n";
        close(sock);
        return 1;
    }

    send(sock, filepath.c_str(), filepath.size() + 1, 0);
    usleep(50000);

    char buffer[4096];
    size_t totalSent = 0;
    while (inFile.read(buffer, sizeof(buffer)) || inFile.gcount() > 0) {
        send(sock, buffer, static_cast<size_t>(inFile.gcount()), 0);
        totalSent += static_cast<size_t>(inFile.gcount());
    }

    cout << "Sent " << totalSent << " bytes successfully.\n";
    inFile.close();
    close(sock);
    return 0;
}
