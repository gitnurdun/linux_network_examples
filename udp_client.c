/*
 * UDP Client Example
 * 
 * This example demonstrates a basic UDP client that sends a message to a server
 * and receives a response. UDP is connectionless, so no connection is established.
 * 
 * Concepts covered:
 * - Creating a UDP socket
 * - Sending and receiving datagrams
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <arpa/inet.h>  // Internet operations
#include <netinet/in.h> // Internet address family

#define SERVER_IP "127.0.0.1"  // IP address of the server
#define SERVER_PORT 8081       // Port number of the server
#define BUFFER_SIZE 1024       // Size of the buffer for sending/receiving data

int main() {
    int sock = 0;                     // Socket file descriptor
    struct sockaddr_in serv_addr;     // Server address structure
    char buffer[BUFFER_SIZE] = {0};   // Buffer for receiving data
    char *hello = "Hello from UDP client"; // Message to send to server
    
    // Create socket file descriptor
    // AF_INET: IPv4 Internet protocols
    // SOCK_DGRAM: UDP (connectionless, unreliable, unsequenced)
    // 0: Protocol (0 means use default for SOCK_DGRAM, which is UDP)
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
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
    
    // Send message to server
    // sendto() is used for connectionless sockets
    // It requires the destination address as a parameter
    if (sendto(sock, hello, strlen(hello), 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Sendto failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Hello message sent to server\n");
    
    // Receive response from server
    // recvfrom() is used for connectionless sockets
    // It can optionally return the sender's address
    socklen_t len = sizeof(serv_addr);
    int valread = recvfrom(sock, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&serv_addr, &len);
    if (valread < 0) {
        perror("Recvfrom failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Server response: %s\n", buffer);
    
    // Close the socket
    close(sock);
    
    return 0;
}