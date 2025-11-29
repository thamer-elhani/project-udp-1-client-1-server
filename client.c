// udp_client.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#define SERVER_IP "127.0.0.1"
#define PORT 8080
#define BUFFER_SIZE 1024

void handle_error(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    int num_to_request;

    // 1. Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        handle_error("socket creation failed");
    }

    // Zero out the server address structure
    memset(&server_addr, 0, sizeof(server_addr));

    // 2. Fill server information
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) <= 0) {
        handle_error("invalid address/ address not supported");
    }

    while (1) {
        // Get number from user
        printf("Enter the number of random integers to request (0-100), or -1 to exit: ");
        if (scanf("%d", &num_to_request) != 1) {
            // Clear input buffer on invalid input
            while (getchar() != '\n');
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        if (num_to_request == -1) {
            printf("Sending shutdown signal to server...\n");
            sendto(sockfd, "shutdown", strlen("shutdown"), 0,
                   (const struct sockaddr *)&server_addr, sizeof(server_addr));
            break; // Exit the loop
        }


        if (num_to_request < 0 || num_to_request > 100) {
            printf("Number must be between 0 and 100.\n");
            continue;
        }

        // Convert number to string to send
        snprintf(buffer, BUFFER_SIZE, "%d", num_to_request);

        // 3. Send the number to the server
        sendto(sockfd, buffer, strlen(buffer), 0,
               (const struct sockaddr *)&server_addr, sizeof(server_addr));

        printf("Requested %d random numbers from the server.\n", num_to_request);

        // 4. Receive the list of numbers from the server
        socklen_t server_addr_len = sizeof(server_addr);
        ssize_t n_bytes = recvfrom(sockfd, (char *)buffer, BUFFER_SIZE, 0,
                                   (struct sockaddr *)&server_addr, &server_addr_len);

        if (n_bytes < 0) {
            handle_error("recvfrom failed");
        }

        if (n_bytes > 0 && (n_bytes % sizeof(int) == 0)) {
            int received_count = n_bytes / sizeof(int);
            int *random_numbers = (int *)buffer;

            printf("Received %d random numbers: [", received_count);
            for (int i = 0; i < received_count; i++) {
                printf("%d%s", random_numbers[i], (i == received_count - 1) ? "" : ", ");
            }
            printf("]\n\n");
        } else if (n_bytes == 0) {
             printf("Received an empty list from the server.\n\n");
        } else {
            printf("Received corrupted data from server.\n\n");
        }
    }

    printf("Client is shutting down.\n");
    close(sockfd);
    return 0;
}