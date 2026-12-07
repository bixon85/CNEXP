#include <iostream>
#include <sstream>
#include <string>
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
    addr.sin_port = htons(8012);

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("Bind failed");
        return 1;
    }
    listen(serverFd, 5);
    cout << "[Arithmetic Server] Listening on port 8012...\n";

    int clientFd = accept(serverFd, nullptr, nullptr);
    char buf[256] = {};
    while (true) {
        ssize_t n = recv(clientFd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        buf[n] = '\0';

        string req(buf);
        if (req == "exit") break;

        istringstream iss(req);
        double a, b;
        char op;
        string reply;
        if (iss >> a >> op >> b) {
            double res = 0;
            bool ok = true;
            switch (op) {
                case '+': res = a + b; break;
                case '-': res = a - b; break;
                case '*': res = a * b; break;
                case '/':
                    if (b == 0) { reply = "Error: Division by zero"; ok = false; }
                    else res = a / b;
                    break;
                default: reply = "Error: Unknown operator"; ok = false;
            }
            if (ok) reply = "Result = " + to_string(res);
        } else {
            reply = "Invalid format. Use: <num1> <op> <num2>";
        }
        send(clientFd, reply.c_str(), reply.size(), 0);
    }

    close(clientFd);
    close(serverFd);
    return 0;
}
