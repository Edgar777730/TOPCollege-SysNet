#include <network_common.hpp>
#include <iostream>
#include <string>

constexpr const char* SERVER_IP = "127.0.0.1";
constexpr int PORT = 12345;

int main() {
    Startup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket error\n";
        Cleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        std::cerr << "Connection failed\n";
        close(sock);
        Cleanup();
        return 1;
    }

    char buffer[512]{};
    while (true) {
        int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) break;

        std::string msg(buffer, bytes);
        if (msg.find("START") != std::string::npos) {
            std::cout << "\nBoth players ready! Enter your move [R - Rock, P - Paper, S - Scissors]: ";
            std::string choice;
            std::cin >> choice;
            send(sock, choice.c_str(), static_cast<netsize_t>(choice.size()), 0);
            std::cout << "Waiting for opponent's move...\n";
        }
        else {
            std::cout << "\n" << msg << "\n";
        }
    }

    close(sock);
    Cleanup();
    return 0;
}
