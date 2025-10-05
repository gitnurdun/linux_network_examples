/*
 * Domain Socket (IPC) Client Example
 * 
 * This example demonstrates how to use Unix domain sockets for inter-process
 * communication (IPC) on the same machine. Domain sockets are more efficient
 * than network sockets for local communication since they don't involve
 * the network stack.
 * 
 * Concepts covered:
 * - Creating Unix domain sockets
 * - Connecting to a domain socket server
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
    int sock = 0;                     // Socket file descriptor
    struct sockaddr_un serv_addr;     // Server address structure
    char buffer[BUFFER_SIZE] = {0};   // Buffer for receiving data
    char *hello = "Hello from domain socket client"; // Message to send to server
    
    // Create socket file descriptor
    // AF_UNIX: Unix domain socket (local IPC)
    // SOCK_STREAM: Connection-oriented, reliable, sequenced
    if ((sock = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }
    
    // Configure server address structure
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sun_family = AF_UNIX;
    strncpy(serv_addr.sun_path, SOCKET_PATH, sizeof(serv_addr.sun_path) - 1);
    
    // Connect to the server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Connected to domain socket server\n");
    
    // Send message to server
    if (send(sock, hello, strlen(hello), 0) < 0) {
        perror("Send failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Message sent to server: %s\n", hello);
    
    // Receive response from server
    int valread = read(sock, buffer, BUFFER_SIZE);
    if (valread < 0) {
        perror("Read failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Server response: %s\n", buffer);
    
    // Close the socket
    close(sock);
    
    return 0;
}