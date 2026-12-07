#include <iostream>
#include <sstream>
#include <string>
#include <cmath>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main() {
    const double PI = acos(-1.0);
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8013);

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("Bind failed");
        return 1;
    }
    listen(serverFd, 5);
    cout << "[Trigonometry Server] Listening on port 8013...\n";

    int clientFd = accept(serverFd, nullptr, nullptr);
    char buf[256] = {};
    while (true) {
        ssize_t n = recv(clientFd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        buf[n] = '\0';

        string req(buf);
        if (req == "exit") break;

        istringstream iss(req);
        string fn;
        double deg;
        string reply;
        if (iss >> fn >> deg) {
            double rad = deg * PI / 180.0;
            if (fn == "sin") reply = "sin(" + to_string(deg) + ") = " + to_string(sin(rad));
            else if (fn == "cos") reply = "cos(" + to_string(deg) + ") = " + to_string(cos(rad));
            else if (fn == "tan") reply = "tan(" + to_string(deg) + ") = " + to_string(tan(rad));
            else reply = "Supported functions: sin, cos, tan (angle in degrees)";
        } else {
            reply = "Invalid format. Use: <sin|cos|tan> <angle_deg>";
        }
        send(clientFd, reply.c_str(), reply.size(), 0);
    }

    close(clientFd);
    close(serverFd);
    return 0;
}
