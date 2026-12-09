#include <network_common.hpp>
#include <iostream>
#include <string>

constexpr const char* SERVER_IP = "127.0.0.1";
constexpr int PORT = 12345;

int main() {
    Startup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) return 1;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        std::cerr << "Unable to connect to server\n";
        close(sock);
        Cleanup();
        return 1;
    }

    std::cout << "Enter your nickname: ";
    std::string nickname;
    std::getline(std::cin, nickname);
    if (nickname.empty()) nickname = "Anonymous";

    send(sock, nickname.c_str(), static_cast<netsize_t>(nickname.size()), 0);
    std::cout << "Connected! Type messages (type .exit to quit):\n";

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == ".exit") break;
        if (!line.empty()) {
            send(sock, line.c_str(), static_cast<netsize_t>(line.size()), 0);
        }
    }

    close(sock);
    Cleanup();
    return 0;
}
