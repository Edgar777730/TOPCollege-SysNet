#include <network_common.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <array>

constexpr int PORT = 25565;
constexpr int BUFFER_SIZE = 1024;

struct MovePacket {
    int player_num;
    int cell;
};

bool isSameAddr(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_family == b.sin_family &&
        a.sin_port == b.sin_port &&
        a.sin_addr.s_addr == b.sin_addr.s_addr;
}

std::string addrToStr(const sockaddr_in& addr) {
    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr.sin_addr, ip, INET_ADDRSTRLEN);
    return std::string(ip) + ":" + std::to_string(ntohs(addr.sin_port));
}

char checkGameEnd(const std::array<char, 9>& board) {
    const int wins[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
    };

    for (const auto& w : wins) {
        if (board[w[0]] != ' ' && board[w[0]] == board[w[1]] && board[w[1]] == board[w[2]]) {
            return board[w[0]];
        }
    }

    for (char c : board) {
        if (c == ' ') return ' ';
    }
    return 'D';
}

void sendText(socket_t sock, const sockaddr_in& addr, const std::string& text) {
    sendto(sock, text.c_str(), static_cast<int>(text.size()), 0,
        reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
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
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(sock, reinterpret_cast<const sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        std::cerr << "Bind failed\n";
        closesocket(sock);
        Cleanup();
        return 1;
    }

    std::cout << "UDP Tic-Tac-Toe Server started on port " << PORT << ". Waiting for 2 players...\n";

    std::vector<sockaddr_in> players;
    const char symbols[2] = { 'X', 'O' };
    std::array<char, 9> board;
    board.fill(' ');
    int turn = 0;

    char buffer[BUFFER_SIZE];
    sockaddr_in client_addr{};
    socklen_t addr_len = sizeof(client_addr);

    while (true) {
        std::memset(buffer, 0, BUFFER_SIZE);
        int bytes = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
            reinterpret_cast<sockaddr*>(&client_addr), &addr_len);
        if (bytes <= 0) continue;

        int player_idx = -1;
        for (size_t i = 0; i < players.size(); ++i) {
            if (isSameAddr(players[i], client_addr)) {
                player_idx = static_cast<int>(i);
                break;
            }
        }

        if (player_idx == -1) {
            std::string msg(buffer, bytes);
            if (players.size() < 2 && msg == "JOIN") {
                players.push_back(client_addr);
                int p_num = static_cast<int>(players.size());
                std::cout << "Player " << p_num << " (" << symbols[p_num - 1]
                    << ") connected from " << addrToStr(client_addr) << "\n";

                sendText(sock, client_addr, "WELCOME:" + std::to_string(p_num) + ":" + symbols[p_num - 1]);

                if (players.size() == 2) {
                    std::string b_str(board.begin(), board.end());
                    sendText(sock, players[0], "BOARD:" + b_str + ":1");
                    sendText(sock, players[1], "BOARD:" + b_str + ":1");
                }
            }
            else {
                sendText(sock, client_addr, "ERROR:Server is full (2/2 players). Connection denied.");
            }
            continue;
        }

        if (players.size() < 2) {
            sendText(sock, client_addr, "WAIT:Waiting for second player...");
            continue;
        }

        if (bytes == sizeof(MovePacket)) {
            MovePacket move;
            std::memcpy(&move, buffer, sizeof(MovePacket));

            if (player_idx != turn) {
                sendText(sock, client_addr, "ERROR:Not your turn!");
                continue;
            }

            if (move.player_num != player_idx + 1 || move.cell < 0 || move.cell > 8 || board[move.cell] != ' ') {
                sendText(sock, client_addr, "ERROR:Invalid move! Cell is occupied or out of range (0-8).");
                continue;
            }

            board[move.cell] = symbols[player_idx];
            std::string b_str(board.begin(), board.end());

            char res = checkGameEnd(board);
            if (res != ' ') {
                std::string end_msg;
                if (res == 'D') {
                    end_msg = "END:" + b_str + ":Game over! It's a DRAW.";
                }
                else {
                    int win_idx = (res == 'X') ? 0 : 1;
                    end_msg = "END:" + b_str + ":Winner is Player " + std::to_string(win_idx + 1) +
                        " (symbol '" + res + "', address " + addrToStr(players[win_idx]) + ")";
                }

                sendText(sock, players[0], end_msg);
                sendText(sock, players[1], end_msg);
                std::cout << end_msg << "\n";

                players.clear();
                board.fill(' ');
                turn = 0;
                std::cout << "Game reset. Waiting for new players...\n";
            }
            else {
                turn = 1 - turn;
                int next_player = turn + 1;
                sendText(sock, players[0], "BOARD:" + b_str + ":" + std::to_string(next_player));
                sendText(sock, players[1], "BOARD:" + b_str + ":" + std::to_string(next_player));
            }
        }
    }

    closesocket(sock);
    Cleanup();
    return 0;
}
