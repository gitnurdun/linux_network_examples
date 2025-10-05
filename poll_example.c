/*
 * poll() Example
 * 
 * This example demonstrates how to use poll() for handling multiple connections.
 * poll() is similar to select() but has some advantages:
 * - No limit on the number of file descriptors (unlike FD_SETSIZE in select)
 * - More efficient for large numbers of file descriptors
 * - Simpler interface (single array vs three sets in select)
 * 
 * Concepts covered:
 * - Using poll() to monitor multiple file descriptors
 * - Handling POLLIN, POLLOUT, and POLLERR events
 * - Managing dynamic arrays of pollfd structures
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <poll.h>       // poll() function
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations

#define PORT 8083       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data
#define MAX_CLIENTS 10   // Maximum number of clients

int main() {
    int server_fd;                    // Server socket file descriptor
    struct sockaddr_in address;       // Server address structure
    int opt = 1;                      // Socket option value
    int addrlen = sizeof(address);    // Size of address structure
    char buffer[BUFFER_SIZE];         // Buffer for receiving data
    
    // Array of pollfd structures
    struct pollfd fds[MAX_CLIENTS + 1];  // +1 for server socket
    int nfds = 1;  // Number of file descriptors (starts with just server socket)
    
    // Initialize pollfd array
    for (int i = 0; i < MAX_CLIENTS + 1; i++) {
        fds[i].fd = -1;        // -1 means slot is empty
        fds[i].events = 0;     // No events to monitor initially
        fds[i].revents = 0;    // No events received initially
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
    
    // Start listening for connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Add server socket to poll array
    fds[0].fd = server_fd;
    fds[0].events = POLLIN;  // Monitor for incoming connections
    
    printf("Server listening on port %d\n", PORT);
    printf("Use poll() to handle multiple connections\n");
    
    // Main server loop
    while (1) {
        // Wait for activity on any of the sockets
        // -1 means wait indefinitely
        int poll_count = poll(fds, nfds, -1);
        
        if (poll_count == -1) {
            perror("Poll failed");
            break;
        }
        
        // Check each file descriptor for activity
        for (int i = 0; i < nfds; i++) {
            // Skip empty slots
            if (fds[i].fd == -1) {
                continue;
            }
            
            // Check for errors
            if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                if (i == 0) {
                    // Error on server socket
                    printf("Error on server socket\n");
                    exit(EXIT_FAILURE);
                } else {
                    // Error on client socket
                    printf("Error on client socket %d\n", fds[i].fd);
                    close(fds[i].fd);
                    fds[i].fd = -1;
                    continue;
                }
            }
            
            // Check for activity on server socket (new connection)
            if (i == 0 && fds[i].revents & POLLIN) {
                int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
                
                if (new_socket < 0) {
                    perror("Accept error");
                    continue;
                }
                
                printf("New connection: socket fd is %d, IP is %s, port is %d\n",
                       new_socket, inet_ntoa(address.sin_addr), ntohs(address.sin_port));
                
                // Add new socket to poll array
                int j;
                for (j = 1; j < MAX_CLIENTS + 1; j++) {
                    if (fds[j].fd == -1) {
                        fds[j].fd = new_socket;
                        fds[j].events = POLLIN;  // Monitor for incoming data
                        if (nfds <= j + 1) {
                            nfds = j + 1;
                        }
                        printf("Adding to poll array at index %d\n", j);
                        break;
                    }
                }
                
                // If no space left in array
                if (j == MAX_CLIENTS + 1) {
                    printf("Too many clients, connection rejected\n");
                    close(new_socket);
                }
            }
            // Check for activity on client sockets (data from clients)
            else if (i > 0 && fds[i].revents & POLLIN) {
                int sd = fds[i].fd;
                
                // Read data from client
                int valread = read(sd, buffer, BUFFER_SIZE);
                
                if (valread == 0) {
                    // Client disconnected
                    getpeername(sd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
                    printf("Client disconnected: IP %s, port %d\n",
                           inet_ntoa(address.sin_addr), ntohs(address.sin_port));
                    
                    // Close the socket and mark as empty in poll array
                    close(sd);
                    fds[i].fd = -1;
                } else {
                    // Process the data received from client
                    buffer[valread] = '\0';  // Null-terminate the string
                    printf("Received message from client: %s\n", buffer);
                    
                    // Echo the message back to client
                    if (send(sd, buffer, strlen(buffer), 0) < 0) {
                        perror("Send failed");
                        close(sd);
                        fds[i].fd = -1;
                    }
                }
            }
        }
    }
    
    // Close all sockets
    close(server_fd);
    for (int i = 1; i < MAX_CLIENTS + 1; i++) {
        if (fds[i].fd != -1) {
            close(fds[i].fd);
        }
    }
    
    return 0;
}