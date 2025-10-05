/*
 * Non-blocking I/O with select() Example
 * 
 * This example demonstrates how to use select() for non-blocking I/O operations.
 * select() allows a program to monitor multiple file descriptors and wait until
 * one or more of them become "ready" for some class of I/O operation.
 * 
 * Concepts covered:
 * - Setting sockets to non-blocking mode
 * - Using select() to monitor multiple file descriptors
 * - Handling ready file descriptors
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <sys/select.h> // select() function
#include <fcntl.h>      // File control options
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations
#include <errno.h>      // Error number definitions

#define PORT 8082       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data
#define MAX_CLIENTS 10   // Maximum number of clients

// Function to set a socket to non-blocking mode
int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        return -1;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int main() {
    int server_fd;                    // Server socket file descriptor
    int client_sockets[MAX_CLIENTS];  // Array to hold client socket file descriptors
    int max_sd;                       // Maximum file descriptor number
    struct sockaddr_in address;       // Server address structure
    int opt = 1;                      // Socket option value
    int addrlen = sizeof(address);    // Size of address structure
    char buffer[BUFFER_SIZE];         // Buffer for receiving data
    
    // Initialize client sockets array
    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_sockets[i] = 0;  // 0 means slot is empty
    }
    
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
    
    // Configure server address structure
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    // Bind the socket to the specified address and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Set server socket to non-blocking mode
    if (set_nonblocking(server_fd) < 0) {
        perror("Failed to set server socket to non-blocking");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Start listening for connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Server listening on port %d (non-blocking mode)\n", PORT);
    printf("Use select() to handle multiple connections\n");
    
    // Main server loop
    while (1) {
        fd_set readfds;  // File descriptor set for select()
        
        // Clear the file descriptor set
        FD_ZERO(&readfds);
        
        // Add server socket to the set
        FD_SET(server_fd, &readfds);
        max_sd = server_fd;
        
        // Add client sockets to the set
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_sockets[i];
            
            // If valid socket descriptor, add to read list
            if (sd > 0) {
                FD_SET(sd, &readfds);
            }
            
            // Keep track of the highest file descriptor number
            if (sd > max_sd) {
                max_sd = sd;
            }
        }
        
        // Wait for activity on one of the sockets
        // Timeout is set to NULL, which means wait indefinitely
        int activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);
        
        if (activity < 0 && errno != EINTR) {
            perror("Select error");
            break;
        }
        
        // Check if there's activity on the server socket (new connection)
        if (FD_ISSET(server_fd, &readfds)) {
            int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
            
            if (new_socket < 0) {
                perror("Accept error");
                continue;
            }
            
            printf("New connection: socket fd is %d, IP is %s, port is %d\n",
                   new_socket, inet_ntoa(address.sin_addr), ntohs(address.sin_port));
            
            // Set new socket to non-blocking mode
            if (set_nonblocking(new_socket) < 0) {
                perror("Failed to set new socket to non-blocking");
                close(new_socket);
                continue;
            }
            
            // Add new socket to array of sockets
            int i;
            for (i = 0; i < MAX_CLIENTS; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = new_socket;
                    printf("Adding to list of sockets at index %d\n", i);
                    break;
                }
            }
            
            // If no space left in array
            if (i == MAX_CLIENTS) {
                printf("Too many clients, connection rejected\n");
                close(new_socket);
            }
        }
        
        // Check for activity on client sockets (data from clients)
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_sockets[i];
            
            if (FD_ISSET(sd, &readfds)) {
                // Check if it was for closing, and also read the incoming data
                int valread = read(sd, buffer, BUFFER_SIZE);
                
                if (valread == 0) {
                    // Client disconnected
                    getpeername(sd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
                    printf("Client disconnected: IP %s, port %d\n",
                           inet_ntoa(address.sin_addr), ntohs(address.sin_port));
                    
                    // Close the socket and mark as 0 in list for reuse
                    close(sd);
                    client_sockets[i] = 0;
                } else {
                    // Process the data received from client
                    buffer[valread] = '\0';  // Null-terminate the string
                    printf("Received message from client: %s\n", buffer);
                    
                    // Echo the message back to client
                    if (send(sd, buffer, strlen(buffer), 0) < 0) {
                        perror("Send failed");
                        close(sd);
                        client_sockets[i] = 0;
                    }
                }
            }
        }
    }
    
    // Close all sockets
    close(server_fd);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (client_sockets[i] != 0) {
            close(client_sockets[i]);
        }
    }
    
    return 0;
}