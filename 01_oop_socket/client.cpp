#include "TcpSocket.hpp"
#include <iostream>
#include <windows.h>

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    try {
        WinSockContext wsa;
        TcpSocket client;
        client.connectTo("127.0.0.1", 12345);

        std::cout << "[Client] Connected! Enter text (type .exit to quit):" << std::endl;
        std::string input;
        while (std::getline(std::cin, input)) {
            if (input == ".exit") break;
            if (!input.empty()) {
                client.sendText(input);
            }
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "[Error] " << ex.what() << std::endl;
        return 1;
    }
    return 0;
}
