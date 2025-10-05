/*
 * Multiprocess Server Example
 * 
 * This example demonstrates how to create a multiprocess server that can handle
 * multiple clients concurrently using fork(). Each client connection is handled
 * in a separate process, allowing the server to process multiple clients simultaneously.
 * 
 * Concepts covered:
 * - Creating processes with fork()
 * - Handling parent and child processes
 * - Proper process cleanup with wait()
 * - Avoiding zombie processes
 * - Sharing file descriptors between processes
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <sys/wait.h>   // Wait functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations
#include <signal.h>     // Signal handling functions
#include <errno.h>      // Error number definitions

#define PORT 8087       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

// Global variable to control server loop
volatile sig_atomic_t server_running = 1;

// Signal handler for SIGINT (Ctrl+C)
void sigint_handler(int sig) {
    printf("\nReceived signal %d (SIGINT). Shutting down server gracefully...\n", sig);
    server_running = 0;
}

// Function to set up signal handlers
void setup_signal_handlers() {
    struct sigaction sa_int;
    
    // Set up SIGINT handler (Ctrl+C)
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    
    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction SIGINT failed");
        exit(EXIT_FAILURE);
    }
    
    // Set SIGCHLD to SIG_IGN to automatically reap zombie processes
    signal(SIGCHLD, SIG_IGN);
    
    printf("Signal handlers set up successfully\n");
}

// Function to handle client connections (child process)
void handle_client(int client_socket, struct sockaddr_in client_addr) {
    printf("Child process %d: Handling client (IP: %s, Port: %d)\n",
           getpid(), inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    
    // Send welcome message to client
    char* welcome_msg = "Welcome to the multiprocess server!\n";
    if (send(client_socket, welcome_msg, strlen(welcome_msg), 0) < 0) {
        perror("Send welcome message failed");
        close(client_socket);
        exit(EXIT_FAILURE);
    }
    
    // Client communication loop
    char buffer[BUFFER_SIZE];
    while (1) {
        // Receive message from client
        int valread = read(client_socket, buffer, BUFFER_SIZE);
        
        if (valread == 0) {
            // Client disconnected
            printf("Child process %d: Client disconnected\n", getpid());
            break;
        } else if (valread < 0) {
            perror("Read error");
            break;
        } else {
            // Process the data received from client
            buffer[valread] = '\0';  // Null-terminate the string
            printf("Child process %d: Received message from client: %s", 
                   getpid(), buffer);
            
            // Echo the message back to client
            if (send(client_socket, buffer, strlen(buffer), 0) < 0) {
                perror("Send failed");
                break;
            }
        }
    }
    
    // Close the client socket
    close(client_socket);
    
    printf("Child process %d: Finished handling client\n", getpid());
    
    // Exit the child process
    exit(EXIT_SUCCESS);
}

int main() {
    int server_fd;                    // Server socket file descriptor
    struct sockaddr_in address;       // Server address structure
    int opt = 1;                      // Socket option value
    int addrlen = sizeof(address);    // Size of address structure
    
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
    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Multiprocess server listening on port %d\n", PORT);
    printf("Each client will be handled in a separate process\n");
    printf("Press Ctrl+C to stop the server\n");
    
    // Main server loop
    while (server_running) {
        // Accept a connection from a client
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        
        if (new_socket < 0) {
            if (errno == EINTR) {
                // Interrupted by signal, continue loop to check server_running
                continue;
            } else {
                perror("Accept error");
                continue;
            }
        }
        
        printf("New connection: socket fd is %d, IP is %s, port is %d\n",
               new_socket, inet_ntoa(address.sin_addr), ntohs(address.sin_port));
        
        // Fork a new process to handle the client
        pid_t pid = fork();
        
        if (pid < 0) {
            // Fork failed
            perror("Fork failed");
            close(new_socket);
            continue;
        } else if (pid == 0) {
            // Child process
            // Close the server socket in the child process (not needed)
            close(server_fd);
            
            // Handle the client connection
            handle_client(new_socket, address);
            
            // This point should never be reached
            exit(EXIT_FAILURE);
        } else {
            // Parent process
            // Close the client socket in the parent process (child will handle it)
            close(new_socket);
            
            printf("Child process %d created to handle client\n", pid);
        }
    }
    
    // Close server socket
    close(server_fd);
    
    printf("Server shutdown complete\n");
    
    return 0;
}
