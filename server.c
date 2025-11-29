// udp_server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h> // For seeding random number generator

#define PORT 8080
#define MAX_NUMBERS 100
#define BUFFER_SIZE (MAX_NUMBERS * sizeof(int) + 1) // Buffer to hold 100 ints + null terminator for string

void handle_error(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    char buffer[BUFFER_SIZE];
    socklen_t client_addr_len = sizeof(client_addr);

    // Seed the random number generator
    srand(time(NULL));

    // 1. Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        handle_error("socket creation failed");
    }

    // Zero out the server address structure
    memset(&server_addr, 0, sizeof(server_addr));

    // 2. Fill server information
    server_addr.sin_family = AF_INET; // IPv4
    server_addr.sin_addr.s_addr = INADDR_ANY; // Listen on all available interfaces
    server_addr.sin_port = htons(PORT); // Port number

    // 3. Bind the socket with the server address
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        handle_error("bind failed");
    }

    printf("UDP server listening on port %d...\n", PORT);

    while (1) {
        // 4. Receive message from client
        ssize_t n_bytes = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, // Leave space for null terminator
                                   0, (struct sockaddr *)&client_addr,
                                   &client_addr_len);
        if (n_bytes < 0) {
            handle_error("recvfrom failed");
        }
        buffer[n_bytes] = '\0'; // Null-terminate the received data

        // Get client IP for logging
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);

        // Check for shutdown signal
        if (strcmp(buffer, "shutdown") == 0) {
            printf("Shutdown signal received from %s:%d. Server is shutting down.\n",
                   client_ip, ntohs(client_addr.sin_port));
            break; // Exit the loop to shut down the server
        }

        // Convert received string to integer
        int num_to_generate = atoi(buffer);

        printf("Request from %s:%d for %d random numbers.\n",
               client_ip, ntohs(client_addr.sin_port), num_to_generate);

        // Validate the number
        if (num_to_generate < 0 || num_to_generate > MAX_NUMBERS) {
            printf("Invalid number requested. Sending empty response.\n");
            num_to_generate = 0; // Send back an empty list
        }

        // 5. Generate random numbers and send them back
        int *random_numbers = NULL;
        size_t response_size = num_to_generate * sizeof(int);

        if (num_to_generate > 0) {
            random_numbers = (int *)malloc(response_size);
            if (!random_numbers) handle_error("malloc failed");

            for (int i = 0; i < num_to_generate; i++) {
                random_numbers[i] = rand() % 101; // Random number between 0 and 100
            }
        }

        sendto(sockfd, random_numbers, response_size,
               0, (const struct sockaddr *)&client_addr,
               client_addr_len);

        if (random_numbers) free(random_numbers);
        printf("Sent %d random numbers back to client.\n", num_to_generate);
    }

    // This part is unreachable in this example, but good practice
    close(sockfd);
    return 0;
}
