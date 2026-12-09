#include <network_common.hpp>
#include "Ticket.hpp"
#include <iostream>
#include <string>
#include <limits>

constexpr const char* SERVER_IP = "127.0.0.1";
constexpr int PORT = 12345;

int main() {
    Startup();

    SupportTicket ticket;

    std::cout << "=== Create Support Ticket ===\n";
    std::cout << "Applicant name: ";
    std::getline(std::cin, ticket.applicant_name);

    std::cout << "Issue description: ";
    std::getline(std::cin, ticket.issue_description);

    std::cout << "Priority (Low / Medium / High): ";
    std::getline(std::cin, ticket.priority);

    std::cout << "Estimated resolution time (in hours, e.g. 2.5): ";
    while (!(std::cin >> ticket.resolution_hours) || ticket.resolution_hours < 0.0) {
        std::cin.clear();
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
        std::cout << "Please enter a valid positive number (e.g. 1.5): ";
    }

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket creation error\n";
        Cleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        std::cerr << "Failed to connect to Support Server\n";
        close(sock);
        Cleanup();
        return 1;
    }

    std::vector<char> payload = ticket.serialize();
    uint32_t net_size = htonl(static_cast<uint32_t>(payload.size()));

    send(sock, reinterpret_cast<const char*>(&net_size), sizeof(net_size), 0);
    send(sock, payload.data(), static_cast<netsize_t>(payload.size()), 0);

    char reply[256]{};
    int bytes = recv(sock, reply, sizeof(reply) - 1, 0);
    if (bytes > 0) {
        std::cout << "\n[Server Response]: " << std::string(reply, bytes) << "\n";
    }

    close(sock);
    Cleanup();
    system("pause");
    return 0;
}
