#include <network_common.hpp>
#include "Ticket.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>

constexpr int PORT = 12345;
constexpr const char* LOG_FILE = "tickets.txt";

void printAndSaveTicket(const SupportTicket& t, int ticket_id) {
    std::cout << "\n========================================\n"
        << " NEW SUPPORT TICKET #" << ticket_id << "\n"
        << "========================================\n"
        << " Applicant   : " << t.applicant_name << "\n"
        << " Priority    : " << t.priority << "\n"
        << " Est. Hours  : " << std::fixed << std::setprecision(1) << t.resolution_hours << " h\n"
        << " Description : " << t.issue_description << "\n"
        << "========================================\n";

    std::ofstream out(LOG_FILE, std::ios::app);
    if (out.is_open()) {
        out << "=== Ticket #" << ticket_id << " ===\n"
            << "Applicant: " << t.applicant_name << "\n"
            << "Priority: " << t.priority << "\n"
            << "Estimated Time (hours): " << std::fixed << std::setprecision(1) << t.resolution_hours << "\n"
            << "Description: " << t.issue_description << "\n\n";
        std::cout << "[Server] Saved to " << LOG_FILE << "\n";
    }
    else {
        std::cerr << "[Server] Failed to open " << LOG_FILE << " for writing!\n";
    }
}

int main() {
    Startup();

    socket_t server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed\n";
        Cleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        std::cerr << "Bind failed\n";
        close(server_sock);
        Cleanup();
        return 1;
    }

    listen(server_sock, SOMAXCONN);
    std::cout << "[Support Server] Listening on port " << PORT << "...\n";

    int ticket_counter = 0;

    while (true) {
        socket_t client = accept(server_sock, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        uint32_t net_payload_size = 0;
        int hdr_bytes = recv(client, reinterpret_cast<char*>(&net_payload_size), sizeof(net_payload_size), 0);

        if (hdr_bytes == sizeof(net_payload_size)) {
            uint32_t payload_size = ntohl(net_payload_size);
            std::vector<char> payload(payload_size);

            size_t total_received = 0;
            while (total_received < payload_size) {
                int chunk = recv(client, payload.data() + total_received,
                    static_cast<netsize_t>(payload_size - total_received), 0);
                if (chunk <= 0) break;
                total_received += static_cast<size_t>(chunk);
            }

            if (total_received == payload_size) {
                try {
                    SupportTicket ticket = SupportTicket::deserialize(payload.data(), payload.size());
                    ++ticket_counter;
                    printAndSaveTicket(ticket, ticket_counter);

                    std::string ack = "Ticket #" + std::to_string(ticket_counter) + " accepted and logged.";
                    send(client, ack.c_str(), static_cast<netsize_t>(ack.size()), 0);
                }
                catch (const std::exception& ex) {
                    std::cerr << "[Error] " << ex.what() << "\n";
                }
            }
        }

        close(client);
    }

    close(server_sock);
    Cleanup();
    return 0;
}
