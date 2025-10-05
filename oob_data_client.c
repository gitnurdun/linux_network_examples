/*
 * Out-of-Band Data Client Example
 * 
 * This example demonstrates how to send and receive out-of-band (OOB) data
 * in TCP connections. OOB data is sent with the URG flag and is intended
 * for urgent information that should be processed immediately.
 * 
 * Concepts covered:
 * - Sending out-of-band data with MSG_OOB flag
 * - Receiving out-of-band data
 * - Handling SIGURG signal for OOB data notification
 * - Using select() with OOB data detection
 * - Proper error handling for OOB operations
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <sys/select.h> // select() function
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations
#include <signal.h>     // Signal handling functions
#include <errno.h>      // Error number definitions
#include <fcntl.h>      // File control options

#define SERVER_IP "127.0.0.1"  // IP address of the server
#define SERVER_PORT 8092       // Port number of the server
#define BUFFER_SIZE 1024       // Size of the buffer for sending/receiving data

volatile sig_atomic_t oob_data_received = 0;

// Signal handler for SIGURG (urgent data notification)
void sigurg_handler(int sig) {
    oob_data_received = 1;
    printf("SIGURG received: Out-of-band data is available\n");
}

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};
    
    printf("Out-of-Band Data Client\n");
    printf("======================\n");
    
    // Create TCP socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }
    
    // Configure server address
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Connect to server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Connected to server\n");
    
    // Set up SIGURG handler for OOB data notification
    if (signal(SIGURG, sigurg_handler) == SIG_ERR) {
        perror("Signal setup failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Set this process as the owner of the socket for SIGURG delivery
    if (fcntl(sock, F_SETOWN, getpid()) < 0) {
        perror("fcntl F_SETOWN failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Send regular data
    char *regular_msg = "Regular message from client";
    printf("Sending regular message: %s\n", regular_msg);
    
    if (send(sock, regular_msg, strlen(regular_msg), 0) < 0) {
        perror("Send regular message failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Send out-of-band data
    char *oob_msg = "X";  // Single byte for OOB data
    printf("Sending out-of-band data: %s\n", oob_msg);
    
    if (send(sock, oob_msg, 1, MSG_OOB) < 0) {
        perror("Send OOB data failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Send more regular data
    char *more_regular_msg = "More regular data after OOB";
    printf("Sending regular message: %s\n", more_regular_msg);
    
    if (send(sock, more_regular_msg, strlen(more_regular_msg), 0) < 0) {
        perror("Send regular message failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Wait for response from server
    printf("Waiting for response from server...\n");
    
    // Use select to wait for data with timeout
    fd_set readfds;
    struct timeval timeout;
    
    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);
    
    timeout.tv_sec = 10;   // 10 second timeout
    timeout.tv_usec = 0;
    
    int activity = select(sock + 1, &readfds, NULL, NULL, &timeout);
    
    if (activity < 0) {
        perror("Select error");
    } else if (activity == 0) {
        printf("Timeout waiting for server response\n");
    } else {
        if (FD_ISSET(sock, &readfds)) {
            int valread = read(sock, buffer, BUFFER_SIZE);
            if (valread < 0) {
                perror("Read failed");
            } else if (valread == 0) {
                printf("Server closed connection\n");
            } else {
                buffer[valread] = '\0';
                printf("Received from server: %s\n", buffer);
            }
        }
    }
    
    // Send quit message
    char *quit_msg = "QUIT";
    printf("Sending quit message: %s\n", quit_msg);
    
    if (send(sock, quit_msg, strlen(quit_msg), 0) < 0) {
        perror("Send quit message failed");
    }
    
    printf("Client finished\n");
    
    // Close the socket
    close(sock);
    
    return 0;
}