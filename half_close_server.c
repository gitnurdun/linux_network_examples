/*
 * Half-Close Connection Server Example
 * 
 * This example demonstrates how to properly handle half-closed connections.
 * When a client performs a half-close (shuts down its sending direction),
 * the server can detect this and respond appropriately.
 * 
 * Concepts covered:
 * - Detecting half-closed connections
 * - Using shutdown() for graceful connection termination
 * - Handling SHUT_WR from clients
 * - Proper resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations
#include <signal.h>     // Signal handling functions

#define PORT 8091       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

volatile sig_atomic_t server_running = 1;

// Signal handler for graceful shutdown
void sigint_handler(int sig) {
    printf("\nReceived SIGINT. Shutting down server...\n");
    server_running = 0;
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};
    
    printf("Half-Close Connection Server\n");
    printf("===========================\n");
    
    // Set up signal handler
    signal(SIGINT, sigint_handler);
    
    // Create server socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    // Set socket options
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("Setsockopt failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Configure server address
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    // Bind the socket to the specified address and port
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
    
    printf("Server listening on port %d\n", PORT);
    printf("Press Ctrl+C to stop the server\n");
    
    // Accept a connection from a client
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Client connected: %s:%d\n", 
           inet_ntoa(address.sin_addr), ntohs(address.sin_port));
    
    // Server communication loop
    int message_count = 0;
    while (server_running) {
        // Receive message from client
        int valread = read(new_socket, buffer, BUFFER_SIZE);
        
        if (valread == 0) {
            // Client has closed the connection
            printf("Client has closed the connection\n");
            break;
        } else if (valread < 0) {
            perror("Read failed");
            break;
        }
        
        buffer[valread] = '\0';
        printf("Received: %s\n", buffer);
        
        // Check if client has half-closed (shutdown sending direction)
        if (valread > 0) {
            // Prepare response
            char response[BUFFER_SIZE];
            snprintf(response, BUFFER_SIZE, "Echo: %s (message #%d)", buffer, ++message_count);
            
            // Send response back to client
            if (send(new_socket, response, strlen(response), 0) < 0) {
                perror("Send failed");
                break;
            }
            
            printf("Sent: %s\n", response);
        }
    }
    
    // Demonstrate server-side half-close
    printf("\n--- Server performing half-close ---\n");
    printf("Server shutting down sending direction...\n");
    
    // Send final messages before half-closing
    char *final_messages[] = {
        "Final message 1 from server",
        "Final message 2 from server",
        "Final message 3 from server"
    };
    
    for (int i = 0; i < 3; i++) {
        if (send(new_socket, final_messages[i], strlen(final_messages[i]), 0) < 0) {
            perror("Send failed");
            break;
        }
        printf("Sent: %s\n", final_messages[i]);
        sleep(1);
    }
    
    // Shutdown sending direction only
    if (shutdown(new_socket, SHUT_WR) < 0) {
        perror("Shutdown failed");
    } else {
        printf("Server has closed sending direction\n");
        printf("Server can still receive data from client\n");
    }
    
    // Continue receiving data from client (if any)
    printf("Waiting for any remaining data from client...\n");
    
    while (1) {
        int valread = read(new_socket, buffer, BUFFER_SIZE);
        if (valread == 0) {
            printf("Client has closed connection completely\n");
            break;
        } else if (valread < 0) {
            perror("Read failed");
            break;
        }
        
        buffer[valread] = '\0';
        printf("Received: %s\n", buffer);
    }
    
    printf("Server finished handling client\n");
    
    // Close sockets
    close(new_socket);
    close(server_fd);
    
    return 0;
}