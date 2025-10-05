/*
 * Domain Socket (IPC) Server Example
 * 
 * This example demonstrates how to create a Unix domain socket server for
 * inter-process communication (IPC) on the same machine. Domain sockets are
 * more efficient than network sockets for local communication since they
 * don't involve the network stack.
 * 
 * Concepts covered:
 * - Creating Unix domain sockets
 * - Binding to a file system path
 * - Listening for and accepting connections
 * - Sending and receiving data through domain sockets
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <sys/un.h>     // Unix domain socket structures

#define SOCKET_PATH "/tmp/domain_socket_example"  // Path to the domain socket
#define BUFFER_SIZE 1024                          // Size of the buffer for sending/receiving data

int main() {
    int server_fd, new_socket;        // Socket file descriptors
    struct sockaddr_un address;       // Server address structure
    int addrlen = sizeof(address);    // Size of address structure
    char buffer[BUFFER_SIZE] = {0};   // Buffer for receiving data
    char *hello = "Hello from domain socket server"; // Message to send to client
    
    // Remove any existing socket file
    unlink(SOCKET_PATH);
    
    // Create server socket
    // AF_UNIX: Unix domain socket (local IPC)
    // SOCK_STREAM: Connection-oriented, reliable, sequenced
    if ((server_fd = socket(AF_UNIX, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    // Configure server address structure
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    strncpy(address.sun_path, SOCKET_PATH, sizeof(address.sun_path) - 1);
    
    // Bind the socket to the specified path
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Start listening for connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Domain socket server listening on %s\n", SOCKET_PATH);
    
    // Accept a connection from a client
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Client connected\n");
    
    // Receive message from client
    int valread = read(new_socket, buffer, BUFFER_SIZE);
    if (valread < 0) {
        perror("Read failed");
        close(new_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Client message: %s\n", buffer);
    
    // Send response to client
    if (send(new_socket, hello, strlen(hello), 0) < 0) {
        perror("Send failed");
        close(new_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Response sent to client: %s\n", hello);
    
    // Close the client socket
    close(new_socket);
    
    // Close the server socket
    close(server_fd);
    
    // Remove the socket file
    unlink(SOCKET_PATH);
    
    return 0;
}