#include <network_common.hpp>

#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

constexpr const char* SERVER_IP = "127.0.0.1";
constexpr int SERVER_PORT = 25565;
constexpr int BUFFER_SIZE = 1024;

struct MovePacket {
    int player_num;
    int cell;
};

void drawBoard(const std::string& b) {
    if (b.size() < 9) return;
    std::cout << "\n-------------\n";
    for (int i = 0; i < 9; i += 3) {
        std::cout << "| " << b[i] << " | " << b[i + 1] << " | " << b[i + 2] << " |\n";
        std::cout << "-------------\n";
    }
}

void makeMove(socket_t sock, const sockaddr_in& server_addr, int player_num) {
    MovePacket move;
    move.player_num = player_num;

    while (true) {
        std::cout << "Your move (enter cell 0-8): ";
        if (std::cin >> move.cell && move.cell >= 0 && move.cell <= 8) {
            sendto(sock, reinterpret_cast<const char*>(&move), sizeof(MovePacket), 0,
                reinterpret_cast<const sockaddr*>(&server_addr), sizeof(server_addr));
            break;
        }
        std::cout << "Invalid input! Enter a number from 0 to 8.\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
    }
}

int main() {
    Startup();

    socket_t sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Error creating socket\n";
        Cleanup();
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);

    std::string join_msg = "JOIN";
    sendto(sock, join_msg.c_str(), static_cast<int>(join_msg.size()), 0,
        reinterpret_cast<const sockaddr*>(&server_addr), sizeof(server_addr));

    int my_num = 0;
    char my_sym = '?';
    char buffer[BUFFER_SIZE];

    while (true) {
        std::memset(buffer, 0, BUFFER_SIZE);
        int bytes = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0, nullptr, nullptr);
        if (bytes <= 0) continue;

        std::string msg(buffer, bytes);

        if (msg.rfind("WELCOME:", 0) == 0) {
            my_num = msg[8] - '0';
            my_sym = msg[10];
            std::cout << "Connected! You are Player " << my_num << " (symbol: " << my_sym << ").\n";
            std::cout << "Board cells:\n 0 | 1 | 2\n 3 | 4 | 5\n 6 | 7 | 8\n";
            std::cout << "Waiting for opponent...\n";
        }
        else if (msg.rfind("BOARD:", 0) == 0) {
            std::string board_str = msg.substr(6, 9);
            int turn_player = msg[16] - '0';

            drawBoard(board_str);
            if (turn_player == my_num) {
                makeMove(sock, server_addr, my_num);
            }
            else {
                std::cout << "Player " << turn_player << "'s turn. Waiting...\n";
            }
        }
        else if (msg.rfind("END:", 0) == 0) {
            std::string board_str = msg.substr(4, 9);
            std::string info = msg.substr(14);

            drawBoard(board_str);
            std::cout << "\n>>> " << info << " <<<\n";
            break;
        }
        else if (msg.rfind("ERROR:", 0) == 0) {
            std::string err = msg.substr(6);
            std::cout << "[Server]: " << err << "\n";

            if (my_num == 0) break;

            if (err.find("Invalid move") != std::string::npos) {
                makeMove(sock, server_addr, my_num);
            }
        }
        else if (msg.rfind("WAIT:", 0) == 0) {
            std::cout << msg.substr(5) << "\n";
        }
    }

    system("pause");
    closesocket(sock);
    Cleanup();
    return 0;
}
