#pragma once

#ifndef TCP_SOCKET_HPP
#define TCP_SOCKET_HPP

#include <network_common.hpp>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

class TcpSocket
{
public:
    TcpSocket()
    {
        m_sock = socket(AF_INET, SOCK_STREAM, 0);
        if (m_sock == INVALID_SOCKET)
        {
            throw std::runtime_error("Failed to create socket");
        }
    }

    explicit TcpSocket(socket_t rawSocket) noexcept
        : m_sock(rawSocket)
    {
    }

    ~TcpSocket()
    {
        Close();
    }

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept
        : m_sock(std::exchange(other.m_sock, INVALID_SOCKET))
    {
    }

    TcpSocket& operator=(TcpSocket&& other) noexcept
    {
        if (this != &other)
        {
            Close();
            m_sock = std::exchange(other.m_sock, INVALID_SOCKET);
        }
        return *this;
    }

    void Bind(const std::string& ip, uint16_t port)
    {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0)
        {
            throw std::runtime_error("Invalid IP address");
        }

        if (bind(m_sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1)
        {
            throw std::runtime_error("Failed to bind socket");
        }
    }

    void Listen(int backlog = SOMAXCONN)
    {
        if (listen(m_sock, backlog) == -1)
        {
            throw std::runtime_error("Failed to listen on socket");
        }
    }

    TcpSocket Accept()
    {
        socket_t client = accept(m_sock, nullptr, nullptr);
        if (client == INVALID_SOCKET)
        {
            throw std::runtime_error("Failed to accept connection");
        }
        return TcpSocket(client);
    }

    void Connect(const std::string& ip, uint16_t port)
    {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0)
        {
            throw std::runtime_error("Invalid IP address");
        }

        if (connect(m_sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1)
        {
            throw std::runtime_error("Failed to connect to server");
        }
    }

    void SendMessage(const std::string& message)
    {
        uint32_t netLen = htonl(static_cast<uint32_t>(message.size()));
        SendAll(reinterpret_cast<const char*>(&netLen), sizeof(netLen));
        if (!message.empty())
        {
            SendAll(message.data(), message.size());
        }
    }

    std::string ReceiveMessage()
    {
        uint32_t netLen = 0;
        ReceiveAll(reinterpret_cast<char*>(&netLen), sizeof(netLen));
        uint32_t len = ntohl(netLen);

        std::string result(len, '\0');
        if (len > 0)
        {
            ReceiveAll(result.data(), len);
        }
        return result;
    }

    void Close() noexcept
    {
        if (m_sock != INVALID_SOCKET)
        {
            close(m_sock);
            m_sock = INVALID_SOCKET;
        }
    }

private:
    void SendAll(const char* data, size_t size)
    {
        size_t totalSent = 0;
        while (totalSent < size)
        {
            ssize_t sent = send(
                m_sock,
                data + totalSent,
                static_cast<netsize_t>(size - totalSent),
                0
            );
            if (sent <= 0)
            {
                throw std::runtime_error("Connection closed while sending");
            }
            totalSent += static_cast<size_t>(sent);
        }
    }

    void ReceiveAll(char* data, size_t size)
    {
        size_t totalRead = 0;
        while (totalRead < size)
        {
            ssize_t bytes = recv(
                m_sock,
                data + totalRead,
                static_cast<netsize_t>(size - totalRead),
                0
            );
            if (bytes <= 0)
            {
                throw std::runtime_error("Connection closed while receiving");
            }
            totalRead += static_cast<size_t>(bytes);
        }
    }

    socket_t m_sock = INVALID_SOCKET;
};

#endif // TCP_SOCKET_HPP
