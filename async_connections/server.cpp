#include <network_common.hpp>

#include <vector>
#include <iostream>
#include <cstring>
#include <csignal>
#include <thread>
#include <mutex>
#include <atomic>
#include <list>
#include <string>

std::atomic_bool run = true;
std::mutex mutex;

void HandleConnection(socket_t client, std::string ip)
{
    char data[64];
    while (true)
    {
        ssize_t bytes = recv(client, data, static_cast<netsize_t>(sizeof(data)), 0);
        if (bytes <= 0)
        {
            break;
        }

        std::lock_guard lock(mutex);
        std::cout << "From " << ip << ": ";
        std::cout.write(data, bytes);
        std::cout << std::endl;
    }

    close(client);
}

int main()
{
    Startup();

    auto stopFunc = [](int){ run = false; };
    std::signal(SIGINT, stopFunc);
    std::signal(SIGTERM, stopFunc);

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Error creating socket: " << std::strerror(errno) << std::endl;
        return 1;
    }

    std::string address = "127.0.0.1";
    short port = 12345;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

    int rv = bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error binding socket: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    rv = listen(sock, 1);
    if (rv == -1)
    {
        std::cerr << "Error listening socket: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;

    std::list<std::thread> threadPool;
    std::vector<socket_t> clients;



    while (run)
    {
        sockaddr_in clientAddress{};
        socklen_t socklen = sizeof(clientAddress);

        socket_t client = accept(sock, reinterpret_cast<sockaddr*>(&clientAddress), &socklen);
        if (client == INVALID_SOCKET)
        {
            std::cerr << "Error accepting client: " << std::strerror(errno) << std::endl;
            close(sock);
            return 1;
        }
        clients.push_back(client);
        std::string ip = inet_ntoa(clientAddress.sin_addr);
        ip += ":" + std::to_string(ntohs(clientAddress.sin_port));

        {
            std::lock_guard lock(mutex);
            std::cout << "Connected " << ip << std::endl;
        }

        threadPool.emplace_back(HandleConnection, client, ip,std::ref(clients));
    }

    for (auto& thr : threadPool)
    {
        thr.detach();
    }

    std::cout << "Finished!" << std::endl;

    close(sock);
    Cleanup();
    return 0;
}
