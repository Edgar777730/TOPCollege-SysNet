#include <network_common.hpp>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>

constexpr const char* SERVER_IP = "127.0.0.1";
constexpr int PORT = 12345;

std::atomic<bool> is_running{ true };

void receiveLoop(socket_t sock) {
    char buffer[1024]{};
    while (is_running) {
        int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            if (is_running) {
                std::cout << "\n[Disconnected from server]\n";
                is_running = false;
            }
            break;
        }
        std::string incoming(buffer, bytes);
        std::cout << "\r" << incoming << "\n> " << std::flush;
    }
}

int main() {
    Startup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) return 1;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        std::cerr << "Connection error\n";
        close(sock);
        Cleanup();
        return 1;
    }

    std::cout << "Enter your nickname: ";
    std::string nickname;
    std::getline(std::cin, nickname);
    if (nickname.empty()) nickname = "User";

    send(sock, nickname.c_str(), static_cast<netsize_t>(nickname.size()), 0);
    std::cout << "Joined chat! Type .exit to leave.\n> ";

    std::thread receiver(receiveLoop, sock);

    std::string line;
    while (is_running && std::getline(std::cin, line)) {
        if (line == ".exit") {
            is_running = false;
            break;
        }
        if (!line.empty()) {
            send(sock, line.c_str(), static_cast<netsize_t>(line.size()), 0);
        }
        std::cout << "> " << std::flush;
    }

    is_running = false;
    close(sock);
    if (receiver.joinable()) {
        receiver.join();
    }

    Cleanup();
    return 0;
}
