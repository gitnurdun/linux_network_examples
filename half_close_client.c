/*
 * Half-Close Connection Client Example
 * 
 * This example demonstrates how to properly close one direction of a TCP
 * connection using shutdown(). This is known as a "half-close" and allows
 * one side to signal that it has finished sending data while still being
 * able to receive data from the other side.
 * 
 * Concepts covered:
 * - Using shutdown() for half-closing connections
 * - SHUT_RD, SHUT_WR, and SHUT_RDWR flags
 * - Properly handling half-closed connections
 * - Graceful connection termination
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations

#define SERVER_IP "127.0.0.1"  // IP address of the server
#define SERVER_PORT 8091       // Port number of the server
#define BUFFER_SIZE 1024       // Size of the buffer for sending/receiving data

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};
    
    printf("Half-Close Connection Client\n");
    printf("===========================\n");
    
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
    
    // Send multiple messages to server
    for (int i = 1; i <= 3; i++) {
        char message[BUFFER_SIZE];
        snprintf(message, BUFFER_SIZE, "Message #%d from client", i);
        
        printf("Sending: %s\n", message);
        
        if (send(sock, message, strlen(message), 0) < 0) {
            perror("Send failed");
            break;
        }
        
        // Receive response from server
        int valread = read(sock, buffer, BUFFER_SIZE);
        if (valread < 0) {
            perror("Read failed");
            break;
        } else if (valread == 0) {
            printf("Server closed connection\n");
            break;
        }
        
        buffer[valread] = '\0';
        printf("Received: %s\n", buffer);
        
        sleep(1);  // Wait 1 second between messages
    }
    
    // Demonstrate half-close: stop sending but keep receiving
    printf("\n--- Demonstrating half-close ---\n");
    printf("Client shutting down sending direction...\n");
    
    // Shutdown sending direction only
    if (shutdown(sock, SHUT_WR) < 0) {
        perror("Shutdown failed");
    } else {
        printf("Client has closed sending direction\n");
        printf("Client can still receive data from server\n");
    }
    
    // Continue receiving data from server
    printf("Waiting for final messages from server...\n");
    
    while (1) {
        int valread = read(sock, buffer, BUFFER_SIZE);
        if (valread < 0) {
            perror("Read failed");
            break;
        } else if (valread == 0) {
            printf("Server closed connection completely\n");
            break;
        }
        
        buffer[valread] = '\0';
        printf("Received: %s\n", buffer);
    }
    
    printf("Client finished\n");
    
    // Close the socket
    close(sock);
    
    return 0;
}