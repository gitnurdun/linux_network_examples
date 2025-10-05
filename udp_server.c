/*
 * UDP Server Example
 * 
 * This example demonstrates a basic UDP server that receives messages from clients
 * and sends responses. UDP is connectionless, so no connections are established.
 * 
 * Concepts covered:
 * - Creating a UDP socket
 * - Binding to an address and port
 * - Receiving and sending datagrams
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <arpa/inet.h>  // Internet operations
#include <netinet/in.h> // Internet address family

#define PORT 8081       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

int main() {
    int server_fd;                    // Socket file descriptor
    struct sockaddr_in address;       // Server address structure
    int opt = 1;                      // Socket option value
    char buffer[BUFFER_SIZE] = {0};   // Buffer for receiving data
    char *hello = "Hello from UDP server"; // Message to send to client
    
    // Creating socket file descriptor
    // AF_INET: IPv4 Internet protocols
    // SOCK_DGRAM: UDP (connectionless, unreliable, unsequenced)
    // 0: Protocol (0 means use default for SOCK_DGRAM, which is UDP)
    if ((server_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    // Set socket options
    // SOL_SOCKET: Socket level
    // SO_REUSEADDR: Allow reuse of local addresses
    // &opt: Pointer to option value
    // sizeof(opt): Size of option value
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("Setsockopt failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Configure server address structure
    address.sin_family = AF_INET;         // Address family (IPv4)
    address.sin_addr.s_addr = INADDR_ANY; // Accept connections from any IP
    address.sin_port = htons(PORT);       // Port number (convert to network byte order)
    
    // Bind the socket to the specified address and port
    // This associates the socket with the address and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("UDP Server listening on port %d\n", PORT);
    
    // Receive message from client
    // recvfrom() is used for connectionless sockets
    // It can optionally return the sender's address
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int valread = recvfrom(server_fd, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&client_addr, &client_len);
    if (valread < 0) {
        perror("Recvfrom failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Client message: %s\n", buffer);
    
    // Send response to client
    // sendto() is used for connectionless sockets
    // It requires the destination address as a parameter
    if (sendto(server_fd, hello, strlen(hello), 0, (struct sockaddr *)&client_addr, client_len) < 0) {
        perror("Sendto failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Hello message sent to client\n");
    
    // Close the socket
    close(server_fd);
    
    return 0;
}