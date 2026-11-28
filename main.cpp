#include <iostream>
#include <cstdlib>
#include <netinet/in.h>
#include <unistd.h>

int main() {
    int server = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(
        std::getenv("PORT") ? atoi(std::getenv("PORT")) : 8080
    );

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 10);

    while (true) {
        int client = accept(server, nullptr, nullptr);

        std::string response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 12\r\n"
            "Connection: close\r\n\r\n"
            "Hello World!";

        send(client, response.c_str(), response.size(), 0);
        close(client);
    }
}
