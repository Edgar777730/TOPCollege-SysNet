#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <stdexcept>
#include <utility>

class WinSockContext {
public:
    WinSockContext() {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            throw std::runtime_error("Ошибка инициализации WinSock");
        }
    }
    ~WinSockContext() {
        WSACleanup();
    }
    WinSockContext(const WinSockContext&) = delete;
    WinSockContext& operator=(const WinSockContext&) = delete;
};

class TcpSocket {
public:
    TcpSocket() {
        sock_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (sock_ == INVALID_SOCKET) {
            throw std::runtime_error("Не удалось создать сокет");
        }
    }

    explicit TcpSocket(SOCKET raw_socket) : sock_(raw_socket) {}

    ~TcpSocket() {
        close();
    }

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept : sock_(other.sock_) {
        other.sock_ = INVALID_SOCKET;
    }

    TcpSocket& operator=(TcpSocket&& other) noexcept {
        if (this != &other) {
            close();
            sock_ = other.sock_;
            other.sock_ = INVALID_SOCKET;
        }
        return *this;
    }

    void bindAndListen(const std::string& ip, uint16_t port, int backlog = SOMAXCONN) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

        int opt = 1;
        setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

        if (::bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
            throw std::runtime_error("Ошибка привязки адреса (bind)");
        }
        if (::listen(sock_, backlog) == SOCKET_ERROR) {
            throw std::runtime_error("Ошибка прослушивания (listen)");
        }
    }

    TcpSocket acceptClient() {
        SOCKET client_fd = ::accept(sock_, nullptr, nullptr);
        if (client_fd == INVALID_SOCKET) {
            throw std::runtime_error("Ошибка принятия подключения (accept)");
        }
        return TcpSocket(client_fd);
    }

    void connectTo(const std::string& ip, uint16_t port) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

        if (::connect(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
            throw std::runtime_error("Не удалось подключиться к серверу");
        }
    }

    void sendText(const std::string& text) {
        int sent = ::send(sock_, text.c_str(), static_cast<int>(text.size()), 0);
        if (sent == SOCKET_ERROR) {
            throw std::runtime_error("Ошибка отправки данных");
        }
    }

    std::string receiveText(size_t max_bytes = 1024) {
        std::string buffer(max_bytes, '\0');
        int received = ::recv(sock_, buffer.data(), static_cast<int>(max_bytes), 0);
        if (received <= 0) {
            return {};
        }
        buffer.resize(received);
        return buffer;
    }

    void close() {
        if (sock_ != INVALID_SOCKET) {
            ::closesocket(sock_);
            sock_ = INVALID_SOCKET;
        }
    }

private:
    SOCKET sock_ = INVALID_SOCKET;
};
