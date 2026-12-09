#include "TcpSocket.hpp"
#include <iostream>
#include <windows.h>

int main() {
    SetConsoleOutputCP(CP_UTF8);
    try {
        WinSockContext wsa;
        TcpSocket server;
        server.bindAndListen("127.0.0.1", 12345);

        std::cout << "[Server] Waiting for connection on 127.0.0.1:12345..." << std::endl;
        TcpSocket client = server.acceptClient();
        std::cout << "[Server] Client connected!" << std::endl;

        while (true) {
            std::string msg = client.receiveText();
            if (msg.empty()) {
                std::cout << "[Server] Client disconnected." << std::endl;
                break;
            }
            std::cout << "Received: " << msg << std::endl;
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "[Error] " << ex.what() << std::endl;
        return 1;
    }
    return 0;
}
