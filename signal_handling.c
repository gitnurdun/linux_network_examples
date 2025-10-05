/*
 * Signal Handling with Sockets Example
 * 
 * This example demonstrates proper signal handling in network applications.
 * Signals can interrupt system calls, so we need to handle them correctly
 * to ensure our network application behaves properly.
 * 
 * Concepts covered:
 * - Setting up signal handlers with sigaction()
 * - Handling SIGINT (Ctrl+C) for graceful shutdown
 * - Handling SIGPIPE (broken pipe) to prevent crashes
 * - Using sigprocmask() to block/unblock signals
 * - Proper cleanup on signal reception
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

#define PORT 8085       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

volatile sig_atomic_t server_running = 1;  // Flag to control server loop
int server_fd = -1;                        // Server socket file descriptor

// Signal handler for SIGINT (Ctrl+C)
void sigint_handler(int sig) {
    printf("\nReceived signal %d (SIGINT). Shutting down server gracefully...\n", sig);
    server_running = 0;
}

// Signal handler for SIGPIPE (broken pipe)
void sigpipe_handler(int sig) {
    printf("Received signal %d (SIGPIPE). Broken pipe detected.\n", sig);
    // Just ignore SIGPIPE - send() will return -1 with errno set to EPIPE
}

// Function to set up signal handlers
void setup_signal_handlers() {
    struct sigaction sa_int, sa_pipe;
    
    // Set up SIGINT handler (Ctrl+C)
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;  // No special flags needed
    
    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction SIGINT failed");
        exit(EXIT_FAILURE);
    }
    
    // Set up SIGPIPE handler
    memset(&sa_pipe, 0, sizeof(sa_pipe));
    sa_pipe.sa_handler = sigpipe_handler;
    sigemptyset(&sa_pipe.sa_mask);
    sa_pipe.sa_flags = 0;  // No special flags needed
    
    if (sigaction(SIGPIPE, &sa_pipe, NULL) == -1) {
        perror("sigaction SIGPIPE failed");
        exit(EXIT_FAILURE);
    }
    
    printf("Signal handlers set up successfully\n");
}

// Function to clean up resources
void cleanup() {
    printf("Cleaning up resources...\n");
    
    if (server_fd != -1) {
        close(server_fd);
        printf("Server socket closed\n");
    }
}

int main() {
    struct sockaddr_in address;       // Server address structure
    int opt = 1;                      // Socket option value
    int addrlen = sizeof(address);    // Size of address structure
    char buffer[BUFFER_SIZE];         // Buffer for receiving data
    
    // Set up signal handlers
    setup_signal_handlers();
    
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
    
    printf("Server listening on port %d\n", PORT);
    printf("Press Ctrl+C to stop the server\n");
    
    // Main server loop
    while (server_running) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        
        // Use select with timeout to allow periodic checking of server_running
        struct timeval timeout;
        timeout.tv_sec = 1;   // 1 second timeout
        timeout.tv_usec = 0;
        
        int activity = select(server_fd + 1, &readfds, NULL, NULL, &timeout);
        
        if (activity < 0) {
            if (errno == EINTR) {
                // Interrupted by signal, continue loop to check server_running
                continue;
            } else {
                perror("Select error");
                break;
            }
        } else if (activity == 0) {
            // Timeout, continue loop to check server_running
            continue;
        }
        
        // Check if there's activity on the server socket (new connection)
        if (FD_ISSET(server_fd, &readfds)) {
            int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
            
            if (new_socket < 0) {
                if (errno == EINTR) {
                    // Interrupted by signal, continue loop
                    continue;
                } else {
                    perror("Accept error");
                    continue;
                }
            }
            
            printf("New connection: socket fd is %d, IP is %s, port is %d\n",
                   new_socket, inet_ntoa(address.sin_addr), ntohs(address.sin_port));
            
            // Receive message from client
            int valread = read(new_socket, buffer, BUFFER_SIZE);
            if (valread > 0) {
                buffer[valread] = '\0';  // Null-terminate the string
                printf("Received message from client: %s\n", buffer);
                
                // Echo the message back to client
                char *response = "Message received";
                if (send(new_socket, response, strlen(response), 0) < 0) {
                    if (errno != EPIPE) {  // Ignore broken pipe errors
                        perror("Send failed");
                    }
                }
            }
            
            // Close the client socket
            close(new_socket);
        }
    }
    
    // Clean up resources
    cleanup();
    
    printf("Server shutdown complete\n");
    
    return 0;
}