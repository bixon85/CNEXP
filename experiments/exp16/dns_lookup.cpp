#include <iostream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>

using namespace std;

void lookupByDomain(const string& domain) {
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int status = getaddrinfo(domain.c_str(), nullptr, &hints, &res);
    if (status != 0) {
        cerr << "DNS Lookup failed: " << gai_strerror(status) << "\n";
        return;
    }

    cout << "IP addresses for " << domain << ":\n";
    for (addrinfo* p = res; p != nullptr; p = p->ai_next) {
        char ipStr[INET6_ADDRSTRLEN] = {};
        void* addrPtr = nullptr;
        const char* ver = nullptr;

        if (p->ai_family == AF_INET) {
            auto* ipv4 = reinterpret_cast<sockaddr_in*>(p->ai_addr);
            addrPtr = &(ipv4->sin_addr);
            ver = "IPv4";
        } else if (p->ai_family == AF_INET6) {
            auto* ipv6 = reinterpret_cast<sockaddr_in6*>(p->ai_addr);
            addrPtr = &(ipv6->sin6_addr);
            ver = "IPv6";
        }

        if (addrPtr) {
            inet_ntop(p->ai_family, addrPtr, ipStr, sizeof(ipStr));
            cout << "  [" << ver << "] " << ipStr << "\n";
        }
    }
    freeaddrinfo(res);
}

void lookupByIP(const string& ip) {
    sockaddr_in sa{};
    sa.sin_family = AF_INET;
    if (inet_pton(AF_INET, ip.c_str(), &sa.sin_addr) != 1) {
        cerr << "Invalid IPv4 address format.\n";
        return;
    }

    char host[NI_MAXHOST] = {};
    int status = getnameinfo(reinterpret_cast<sockaddr*>(&sa), sizeof(sa),
                             host, sizeof(host), nullptr, 0, NI_NAMEREQD);
    if (status != 0) {
        cerr << "Reverse DNS failed: " << gai_strerror(status) << "\n";
        return;
    }

    cout << "Hostname for " << ip << ": " << host << "\n";
}

int main() {
    int choice;
    string input;

    cout << "1. URL / Domain -> IP Address\n";
    cout << "2. IP Address -> Hostname / URL\n";
    cout << "Choose option (1 or 2): ";
    cin >> choice;

    if (choice == 1) {
        cout << "Enter domain/URL (e.g. example.com): ";
        cin >> input;
        lookupByDomain(input);
    } else if (choice == 2) {
        cout << "Enter IPv4 address (e.g. 8.8.8.8): ";
        cin >> input;
        lookupByIP(input);
    } else {
        cout << "Invalid choice.\n";
    }
    return 0;
}
