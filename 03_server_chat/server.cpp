#include <network_common.hpp>
#include <iostream>
#include <string>
#include <thread>
#include <mutex>

constexpr int PORT = 12345;
std::mutex io_mutex;

void handleClientSession(socket_t client_sock) {
    char buffer[1024]{};

    // Первым сообщением принимаем никнейм
    int name_len = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
    if (name_len <= 0) {
        close(client_sock);
        return;
    }
    std::string nickname(buffer, name_len);

    {
        std::lock_guard<std::mutex> lock(io_mutex);
        std::cout << ">>> User [" << nickname << "] joined the server.\n";
    }

    while (true) {
        int bytes = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            std::lock_guard<std::mutex> lock(io_mutex);
            std::cout << "<<< User [" << nickname << "] disconnected.\n";
            break;
        }

        std::string text(buffer, bytes);
        std::lock_guard<std::mutex> lock(io_mutex);
        std::cout << "[" << nickname << "]: " << text << "\n";
    }

    close(client_sock);
}

int main() {
    Startup();

    socket_t server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) return 1;

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        close(server_sock);
        Cleanup();
        return 1;
    }

    listen(server_sock, SOMAXCONN);
    std::cout << "[Server Chat] Listening on port " << PORT << "...\n";

    while (true) {
        socket_t client = accept(server_sock, nullptr, nullptr);
        if (client != INVALID_SOCKET) {
            std::thread(handleClientSession, client).detach();
        }
    }

    close(server_sock);
    Cleanup();
    return 0;
}
