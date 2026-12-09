#pragma once

#ifndef NETWORK_COMMON_H
#define NETWORK_COMMON_H

#if defined(_WIN32) || defined(WIN32)

#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

using ssize_t = int;
using socket_t = SOCKET;
using netsize_t = int;

inline void close(socket_t socket)
{
    closesocket(socket);
}

#define Startup() \
WSADATA wsaData{}; \
do if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) \
{ \
    std::cout << "WSAStartup failed" << std::endl; \
    return 1; \
} while (0)

#define Cleanup() WSACleanup()

#else

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#define INVALID_SOCKET -1

using socket_t = int;
using netsize_t = size_t;

inline void Startup() {}
inline void Cleanup() {}

#endif

#endif // NETWORK_COMMON_H
