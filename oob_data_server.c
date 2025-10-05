/*
 * Out-of-Band Data Server Example
 * 
 * This example demonstrates how to handle out-of-band (OOB) data in TCP
 * connections. OOB data is sent with the URG flag and is intended for
 * urgent information that should be processed immediately.
 * 
 * Concepts covered:
 * - Receiving out-of-band data
 * - Handling SIGURG signal for OOB data notification
 * - Using select() with OOB data detection
 * - Using recv() with MSG_OOB flag
 * - Proper error handling for OOB operations
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <sys/select.h> // select() function
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations
#include <signal.h>     // Signal handling functions
#include <errno.h>      // Error number definitions
#include <fcntl.h>      // File control options

#define PORT 8092       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

volatile sig_atomic_t oob_data_received = 0;
int client_socket = -1;

// Signal handler for SIGURG (urgent data notification)
void sigurg_handler(int sig) {
    oob_data_received = 1;
    printf("SIGURG received: Out-of-band data is available\n");
}

// Function to handle out-of-band data
void handle_oob_data() {
    char oob_byte;
    
    // Receive the out-of-band byte
    int result = recv(client_socket, &oob_byte, 1, MSG_OOB);
    
    if (result < 0) {
        if (errno == EINVAL) {
            printf("No OOB data available\n");
        } else {
            perror("Recv OOB data failed");
        }
    } else {
        printf("Received out-of-band data: '%c' (ASCII %d)\n", oob_byte, oob_byte);
    }
    
    oob_data_received = 0;
}

int main() {
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};
    
    printf("Out-of-Band Data Server\n");
    printf("======================\n");
    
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
    
    // Accept a connection from a client
    if ((client_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Client connected: %s:%d\n", 
           inet_ntoa(address.sin_addr), ntohs(address.sin_port));
    
    // Set up SIGURG handler for OOB data notification
    if (signal(SIGURG, sigurg_handler) == SIG_ERR) {
        perror("Signal setup failed");
        close(client_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    // Set this process as the owner of the socket for SIGURG delivery
    if (fcntl(client_socket, F_SETOWN, getpid()) < 0) {
        perror("fcntl F_SETOWN failed");
        close(client_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Waiting for data from client...\n");
    
    // Server communication loop
    while (1) {
        // Check if OOB data is available
        if (oob_data_received) {
            handle_oob_data();
        }
        
        // Use select to wait for data with OOB detection
        fd_set readfds;
        fd_set exceptfds;  // Exceptional condition (OOB data)
        struct timeval timeout;
        
        FD_ZERO(&readfds);
        FD_ZERO(&exceptfds);
        FD_SET(client_socket, &readfds);
        FD_SET(client_socket, &exceptfds);
        
        timeout.tv_sec = 1;   // 1 second timeout
        timeout.tv_usec = 0;
        
        int activity = select(client_socket + 1, &readfds, NULL, &exceptfds, &timeout);
        
        if (activity < 0) {
            if (errno == EINTR) {
                // Interrupted by signal, continue
                continue;
            } else {
                perror("Select error");
                break;
            }
        } else if (activity == 0) {
            // Timeout, continue loop
            continue;
        } else {
            // Check for exceptional condition (OOB data)
            if (FD_ISSET(client_socket, &exceptfds)) {
                printf("Exceptional condition (OOB data) detected by select\n");
                handle_oob_data();
            }
            
            // Check for regular data
            if (FD_ISSET(client_socket, &readfds)) {
                int valread = read(client_socket, buffer, BUFFER_SIZE);
                
                if (valread == 0) {
                    // Client has closed the connection
                    printf("Client has closed the connection\n");
                    break;
                } else if (valread < 0) {
                    perror("Read failed");
                    break;
                }
                
                buffer[valread] = '\0';
                printf("Received from client: %s\n", buffer);
                
                // Check if client wants to quit
                if (strcmp(buffer, "QUIT") == 0) {
                    printf("Client requested to quit\n");
                    break;
                }
                
                // Echo the message back to client
                char response[BUFFER_SIZE];
                snprintf(response, BUFFER_SIZE, "Echo: %s", buffer);
                
                if (send(client_socket, response, strlen(response), 0) < 0) {
                    perror("Send failed");
                    break;
                }
            }
        }
    }
    
    printf("Server finished handling client\n");
    
    // Close sockets
    close(client_socket);
    close(server_fd);
    
    return 0;
}