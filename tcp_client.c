/*
 * TCP Client Example
 * 
 * This example demonstrates a basic TCP client that connects to a server,
 * sends a message, and receives a response.
 * 
 * Concepts covered:
 * - Creating a TCP socket
 * - Connecting to a server
 * - Sending and receiving data
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <arpa/inet.h>  // Internet operations

#define SERVER_IP "127.0.0.1"  // IP address of the server
#define SERVER_PORT 8080       // Port number of the server
#define BUFFER_SIZE 1024       // Size of the buffer for sending/receiving data

int main() {
    int sock = 0;                     // Socket file descriptor
    struct sockaddr_in serv_addr;     // Server address structure
    char buffer[BUFFER_SIZE] = {0};   // Buffer for receiving data
    char *hello = "Hello from client"; // Message to send to server
    
    // Create socket file descriptor
    // AF_INET: IPv4 Internet protocols
    // SOCK_STREAM: TCP (connection-oriented, reliable, sequenced)
    // 0: Protocol (0 means use default for SOCK_STREAM, which is TCP)
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }
    
    // Configure server address structure
    serv_addr.sin_family = AF_INET;        // Address family (IPv4)
    serv_addr.sin_port = htons(SERVER_PORT); // Port number (convert to network byte order)
    
    // Convert IPv4 address from text to binary form
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Connect to the server
    // This establishes a connection to the server specified by serv_addr
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Send message to server
    // send() returns the number of bytes sent, or -1 on error
    if (send(sock, hello, strlen(hello), 0) < 0) {
        perror("Send failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Hello message sent to server\n");
    
    // Receive response from server
    // recv() returns the number of bytes received, or -1 on error
    int valread = read(sock, buffer, BUFFER_SIZE);
    if (valread < 0) {
        perror("Read failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Server response: %s\n", buffer);
    
    // Close the socket
    // This releases the socket resources
    close(sock);
    
    return 0;
}