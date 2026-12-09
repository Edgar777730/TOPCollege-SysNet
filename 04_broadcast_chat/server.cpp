#include <network_common.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>

constexpr int PORT = 12345;

std::vector<socket_t> active_clients;
std::mutex clients_mutex;

void broadcastMessage(const std::string& message, socket_t sender_sock) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (socket_t client : active_clients) {
        if (client != sender_sock) {
            send(client, message.c_str(), static_cast<netsize_t>(message.size()), 0);
        }
    }
}

void removeClient(socket_t sock) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    active_clients.erase(
        std::remove(active_clients.begin(), active_clients.end(), sock),
        active_clients.end()
    );
}

void clientWorker(socket_t client_sock) {
    char buffer[1024]{};

    int name_len = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
    if (name_len <= 0) {
        removeClient(client_sock);
        close(client_sock);
        return;
    }

    std::string nickname(buffer, name_len);
    std::string join_notice = "* " + nickname + " joined the chat *";
    std::cout << join_notice << "\n";
    broadcastMessage(join_notice, client_sock);

    while (true) {
        int bytes = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            break;
        }

        std::string msg_text(buffer, bytes);
        std::string formatted = "[" + nickname + "]: " + msg_text;
        std::cout << formatted << "\n";
        broadcastMessage(formatted, client_sock);
    }

    removeClient(client_sock);
    close(client_sock);

    std::string leave_notice = "* " + nickname + " left the chat *";
    std::cout << leave_notice << "\n";
    broadcastMessage(leave_notice, INVALID_SOCKET);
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
    std::cout << "[Broadcast Chat Server] Running on port " << PORT << "...\n";

    while (true) {
        socket_t client = accept(server_sock, nullptr, nullptr);
        if (client != INVALID_SOCKET) {
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                active_clients.push_back(client);
            }
            std::thread(clientWorker, client).detach();
        }
    }

    close(server_sock);
    Cleanup();
    return 0;
}
