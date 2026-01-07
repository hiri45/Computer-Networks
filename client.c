#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>

#define SERVER_IP "172.23.177.23"
#define PORT 5055
#define BUFFER_SIZE 1024

int client_fd;
int running = 1;

// method to handle sending messages
void *send_messages(void *arg) {
    char buffer[BUFFER_SIZE];

    while (running) {
        printf("Client: ");
        fgets(buffer, BUFFER_SIZE, stdin);

        // Send message to the server
        send(client_fd, buffer, strlen(buffer), 0);

        // If "exit" is typed, terminate
        if (strncmp(buffer, "exit", 4) == 0) {
            printf("Client is closing the connection...\n");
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
            printf("Server: %s", buffer);

            // If the server disconnects, end the client loop
            if (strncmp(buffer, "exit", 4) == 0) {
                printf("Server has disconnected.\n");
                running = 0;
                close(client_fd);
                break;
            }
        }
    }
    return NULL;
}

int main() {
    struct sockaddr_in server_addr;

    // Create the socket
    client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
    server_addr.sin_port = htons(PORT);

    // Connect to the server
    if (connect(client_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("connect");
        exit(EXIT_FAILURE);
    }

    printf("Connected to server!\n");

    // Create threads for sending and receiving
    pthread_t send_thread, recv_thread;
    pthread_create(&send_thread, NULL, send_messages, NULL);
    pthread_create(&recv_thread, NULL, receive_messages, NULL);

    // Wait for both threads to complete
    pthread_join(send_thread, NULL);
    pthread_join(recv_thread, NULL);

    printf("Client connection closed.\n");
    return 0;
}
