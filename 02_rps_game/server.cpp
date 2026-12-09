#include <network_common.hpp>
#include <iostream>
#include <string>
#include <cctype>

constexpr int PORT = 12345;

char normalizeChoice(const std::string& input) {
    if (input.empty()) return '?';
    char c = static_cast<char>(std::toupper(static_cast<unsigned char>(input[0])));
    if (c == 'R' || c == 'P' || c == 'S') return c;
    return '?';
}

std::string choiceName(char c) {
    if (c == 'R') return "Rock";
    if (c == 'P') return "Paper";
    if (c == 'S') return "Scissors";
    return "Unknown";
}

// 0 - ничья, 1 - победа первого, 2 - победа второго
int evaluateRound(char p1, char p2) {
    if (p1 == p2) return 0;
    if ((p1 == 'R' && p2 == 'S') ||
        (p1 == 'S' && p2 == 'P') ||
        (p1 == 'P' && p2 == 'R')) {
        return 1;
    }
    return 2;
}

void sendMessage(socket_t sock, const std::string& msg) {
    send(sock, msg.c_str(), static_cast<netsize_t>(msg.size()), 0);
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

    listen(server_sock, 2);
    std::cout << "[RPS Server] Waiting for 2 players on port " << PORT << "...\n";

    socket_t p1 = accept(server_sock, nullptr, nullptr);
    std::cout << "[RPS Server] Player 1 connected.\n";
    sendMessage(p1, "Welcome Player 1! Waiting for Player 2...\n");

    socket_t p2 = accept(server_sock, nullptr, nullptr);
    std::cout << "[RPS Server] Player 2 connected. Game starts!\n";

    sendMessage(p1, "START");
    sendMessage(p2, "START");

    char buf1[64]{};
    char buf2[64]{};

    int n1 = recv(p1, buf1, sizeof(buf1) - 1, 0);
    int n2 = recv(p2, buf2, sizeof(buf2) - 1, 0);

    if (n1 > 0 && n2 > 0) {
        char c1 = normalizeChoice(std::string(buf1, n1));
        char c2 = normalizeChoice(std::string(buf2, n2));

        std::string res1, res2;
        if (c1 == '?' || c2 == '?') {
            res1 = res2 = "Invalid input received from one of the players. Match aborted.";
        }
        else {
            int winner = evaluateRound(c1, c2);
            std::string summary = "P1 chose " + choiceName(c1) + " | P2 chose " + choiceName(c2) + "\n";
            if (winner == 0) {
                res1 = summary + "Result: DRAW!";
                res2 = summary + "Result: DRAW!";
            }
            else if (winner == 1) {
                res1 = summary + "Result: YOU WIN!";
                res2 = summary + "Result: YOU LOSE!";
            }
            else {
                res1 = summary + "Result: YOU LOSE!";
                res2 = summary + "Result: YOU WIN!";
            }
        }

        sendMessage(p1, res1);
        sendMessage(p2, res2);
        std::cout << "[RPS Server] Round finished.\n";
    }

    close(p1);
    close(p2);
    close(server_sock);
    Cleanup();
    return 0;
}
