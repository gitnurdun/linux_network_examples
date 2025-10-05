/*
 * TCP Server Example
 * 
 * This example demonstrates a basic TCP server that listens for connections,
 * accepts clients, receives messages, and sends responses.
 * 
 * Concepts covered:
 * - Creating a TCP socket
 * - Binding to an address and port
 * - Listening for connections
 * - Accepting client connections
 * - Sending and receiving data
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <arpa/inet.h>  // Internet operations
#include <netinet/in.h> // Internet address family

#define PORT 8080       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

int main() {
    int server_fd, new_socket;                // Socket file descriptors
    struct sockaddr_in address;               // Server address structure
    int opt = 1;                              // Socket option value
    int addrlen = sizeof(address);            // Size of address structure
    char buffer[BUFFER_SIZE] = {0};           // Buffer for receiving data
    char *hello = "Hello from server";        // Message to send to client
    
    // Creating socket file descriptor
    // AF_INET: IPv4 Internet protocols
    // SOCK_STREAM: TCP (connection-oriented, reliable, sequenced)
    // 0: Protocol (0 means use default for SOCK_STREAM, which is TCP)
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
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
    
    // Start listening for connections
    // The second parameter (3) is the maximum number of pending connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Server listening on port %d\n", PORT);
    
    // Accept a connection from a client
    // This blocks until a client connects
    // Returns a new socket file descriptor for the client connection
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Receive message from client
    // read() returns the number of bytes received, or -1 on error
    int valread = read(new_socket, buffer, BUFFER_SIZE);
    if (valread < 0) {
        perror("Read failed");
        close(new_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Client message: %s\n", buffer);
    
    // Send response to client
    // send() returns the number of bytes sent, or -1 on error
    if (send(new_socket, hello, strlen(hello), 0) < 0) {
        perror("Send failed");
        close(new_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Hello message sent to client\n");
    
    // Close the client socket
    close(new_socket);
    
    // Close the server socket
    close(server_fd);
    
    return 0;
}