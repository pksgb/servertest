#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <chrono>

#define PORT 12345

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr{}, client_addr{};
    socklen_t client_len = sizeof(client_addr);

    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    // Disable Nagle's algorithm
    int flag = 1;
    setsockopt(server_fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(int));

    // Bind
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("192.168.1.94");
    server_addr.sin_port = htons(PORT);
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        return 1;
    }

    // Listen
    listen(server_fd, 5);
    std::cout << "Server listening on port " << PORT << "...\n";

    // Prepare 80-byte data
    uint8_t send_data[52];
    for (int i = 0; i < 52; ++i) send_data[i] = i + 200;

    while (true) {
        client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("Accept failed");
            continue;
        }

        setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(int));
        std::cout << "Client connected.\n";

        while (true) {
            uint8_t recv_data[20] = {0};
            ssize_t received = recv(client_fd, recv_data, sizeof(recv_data), MSG_DONTWAIT);

            if (received > 0) {
                std::cout << "Received " << received << " bytes from client:\n";
                for (ssize_t i = 0; i < received; ++i)
                    std::cout << static_cast<int>(recv_data[i]) << " ";
                std::cout << "\n";

                // Respond quickly
                auto start = std::chrono::high_resolution_clock::now();
                send(client_fd, send_data, sizeof(send_data), 0);
                auto end = std::chrono::high_resolution_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
                std::cout << "Sent 52 bytes in " << duration << " ms\n";
            } else if (received == 0) {
                std::cout << "Client disconnected.\n";
                break;
            }

            usleep(1000); // 1ms sleep to reduce CPU usage
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}