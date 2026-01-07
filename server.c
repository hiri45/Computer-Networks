#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>

#define PORT 5055
#define BUFFER_SIZE 1024

int client_fd; // global constant to access in methods
int running = 1; 

// method to handle sending messages
void *send_messages(void *arg) {
    char buffer[BUFFER_SIZE];

    while (running) {
        printf("Server: ");
        fgets(buffer, BUFFER_SIZE, stdin);

        // Send message to the client
        send(client_fd, buffer, strlen(buffer), 0);

        // Check if the server wants to exit
        if (strncmp(buffer, "exit", 4) == 0) {
            printf("Server is closing the connection...\n");
            running = 0;
            close(client_fd);
            break;
        }
    }
    return NULL;
}

// method to handle receiving messages
void *receive_messages(void *arg) {
    char buffer[BUFFER_SIZE];

    while (running) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes = read(client_fd, buffer, BUFFER_SIZE);

        if (bytes > 0) {
            printf("Client: %s", buffer);

            // If client sends "exit", close from client side but not server side
            if (strncmp(buffer, "exit", 4) == 0) {
                printf("Client has disconnected.\n");
                close(client_fd);
                break;
            }
        }
    }
    return NULL;
}

int main() {
    int server_fd, addr_len;
    struct sockaddr_in server_addr, client_addr;

    // Create the socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    // Configure the server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Bind the socket
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    // Listen for a connection
    if (listen(server_fd, 1) == -1) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Server is listening on port %d...\n", PORT);

    // Accept the client connection
    addr_len = sizeof(client_addr);
    client_fd = accept(server_fd, (struct sockaddr *)&client_addr, (socklen_t *)&addr_len);
    if (client_fd == -1) {
        perror("accept");
        exit(EXIT_FAILURE);
    }
    printf("Client connected!\n");

    // Create threads for sending and receiving
    pthread_t send_thread, recv_thread;
    pthread_create(&send_thread, NULL, send_messages, NULL);
    pthread_create(&recv_thread, NULL, receive_messages, NULL);

    // Wait for both threads to complete
    pthread_join(send_thread, NULL);
    pthread_join(recv_thread, NULL);

    // Close the socket
    close(client_fd);
    close(server_fd);
    printf("Server connection closed.\n");

    return 0;
}

    return 0;
}
