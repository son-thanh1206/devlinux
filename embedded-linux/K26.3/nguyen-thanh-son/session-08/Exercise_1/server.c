#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#define SOCKET_PATH "/tmp/monitor.sock"
#define BUFFER_SIZE 256

int main(void)
{
    int server_fd;
    int client_fd;

    struct sockaddr_un server_addr;

    // 1. Create socket
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1)
    {
        perror("socket");
        return EXIT_FAILURE;
    }

    // 2. Configure socket address
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path) - 1);

    // Remove old socket file if it exists
    unlink(SOCKET_PATH);

    // 3. Bind socket
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
    {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    // 4. Listen for connections
    if (listen(server_fd, 5) == -1)
    {
        perror("listen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return EXIT_FAILURE;
    }

    printf("[Daemon]Listening on %s...\n", SOCKET_PATH);

    // 5. Accept client
    while (1)
    {
        struct sockaddr client_addr;
        socklen_t client_addr_len = sizeof(client_addr);
        client_fd = accept(server_fd, &client_addr, &client_addr_len);
        if (client_fd == -1)
        {
            perror("accept");
            close(server_fd);
            unlink(SOCKET_PATH);
            return EXIT_FAILURE;
        }

        printf("[Daemon] Client %s connected", client_addr.sa_data);
        char buffer[BUFFER_SIZE];

        while (1)
        {
            // 6. Receive data
            ssize_t n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
            if (n > 0)
            {
                buffer[n] = '\0';
                printf("Received: %s\n", buffer);

                // 7. Send response
                const char *response = "Hello Client!";

                if (send(client_fd, response, strlen(response), 0) == -1)
                {
                    perror("send");
                }
            }
            else if (n == 0)
            {
                printf("Client disconnected\n");
            }
            else
            {
                perror("recv");
            }

            // 8. Close sockets
            close(client_fd);
        }
    }

    return EXIT_SUCCESS;
}
