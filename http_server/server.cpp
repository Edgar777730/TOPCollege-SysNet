#include <network_common.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cctype>

constexpr int PORT = 8080;
constexpr int BUFFER_SIZE = 4096;

// Формирование HTTP-ответа
std::string buildHttpResponse(const std::string& status, const std::string& body) {
    std::ostringstream response;
    response << "HTTP/1.1 " << status << "\r\n"
        << "Content-Type: text/plain; charset=utf-8\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;
    return response.str();
}

// Извлечение пути из строки вида: "GET /some_dir/file.txt HTTP/1.1"
std::string parseRequestPath(const std::string& request) {
    std::istringstream iss(request);
    std::string method, url, version;
    if (!(iss >> method >> url >> version) || method != "GET") {
        return "";
    }

    size_t query_pos = url.find('?');
    if (query_pos != std::string::npos) {
        url = url.substr(0, query_pos);
    }

    if (!url.empty() && url[0] == '/') {
        url.erase(0, 1);
    }
    return url;
}

// Проверка допустимого расширения (.txt или .log)
bool isAllowedExtension(const std::string& path) {
    size_t dot_pos = path.find_last_of('.');
    if (dot_pos == std::string::npos) {
        return false;
    }

    std::string ext = path.substr(dot_pos);
    for (char& c : ext) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return ext == ".txt" || ext == ".log";
}

int main(int argc, char* argv[]) {
    Startup();

    // Папка, где лежит исполняемый файл сервера (.exe)
    std::string exe_dir = ".";
    if (argc > 0 && argv[0] != nullptr) {
        std::string exe_path(argv[0]);
        size_t last_slash = exe_path.find_last_of("/\\");
        if (last_slash != std::string::npos) {
            exe_dir = exe_path.substr(0, last_slash);
        }
    }

    socket_t server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) {
        std::cerr << "Error creating socket\n";
        Cleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_sock, reinterpret_cast<const sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        std::cerr << "Bind failed on port " << PORT << "\n";
        closesocket(server_sock);
        Cleanup();
        return 1;
    }

    if (listen(server_sock, 10) < 0) {
        std::cerr << "Listen failed\n";
        closesocket(server_sock);
        Cleanup();
        return 1;
    }

    std::cout << "HTTP Server started at http://127.0.0.1:" << PORT << "/\n";
    std::cout << "Root folder: " << exe_dir << "\n";

    char buffer[BUFFER_SIZE];

    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        socket_t client_sock = accept(server_sock, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (client_sock == INVALID_SOCKET) continue;

        int bytes = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            std::string request(buffer);
            std::string rel_path = parseRequestPath(request);

            std::cout << "GET /" << rel_path << "\n";

            std::string response;

            // Разрешаем только .txt и .log без выхода за пределы папки ("..")
            if (!rel_path.empty() &&
                rel_path.find("..") == std::string::npos &&
                isAllowedExtension(rel_path)) {

                std::string full_path = exe_dir + "/" + rel_path;
                std::ifstream file(full_path, std::ios::binary);

                if (file.is_open()) {
                    std::ostringstream content;
                    content << file.rdbuf();
                    response = buildHttpResponse("200 OK", content.str());
                }
                else {
                    response = buildHttpResponse("404 Not Found", "404 Not Found");
                }
            }
            else {
                response = buildHttpResponse("404 Not Found", "404 Not Found");
            }

            send(client_sock, response.c_str(), static_cast<int>(response.size()), 0);
        }

        closesocket(client_sock);
    }

    closesocket(server_sock);
    Cleanup();
    return 0;
}
