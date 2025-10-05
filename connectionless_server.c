/*
 * Connectionless Protocol Server Example
 * 
 * This example demonstrates a server using connectionless protocols (UDP).
 * Connectionless protocols don't establish a connection before sending data,
 * which makes them faster but less reliable than connection-oriented protocols.
 * 
 * Concepts covered:
 * - Creating and using UDP sockets
 * - Binding to an address and port
 * - Receiving and sending data without connection establishment
 * - Handling multiple clients with a single socket
 * - Proper error handling for connectionless communication
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations

#define PORT 8090       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

int main() {
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;
    char buffer[BUFFER_SIZE] = {0};
    
    printf("Connectionless Protocol Server\n");
    printf("=============================\n");
    
    // Create UDP socket
    if ((server_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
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
    
    printf("Server listening on port %d (connectionless)\n", PORT);
    
    // Server loop to receive and respond to messages
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        // Receive message from client
        int valread = recvfrom(server_fd, buffer, BUFFER_SIZE, 0, 
                              (struct sockaddr *)&client_addr, &client_len);
        
        if (valread < 0) {
            perror("Recvfrom failed");
            continue;
        }
        
        buffer[valread] = '\0';
        printf("Received from %s:%d: %s\n", 
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);
        
        // Check if client wants to quit
        if (strcmp(buffer, "QUIT") == 0) {
            printf("Client requested to quit\n");
            break;
        }
        
        // Prepare response
        char response[BUFFER_SIZE];
        snprintf(response, BUFFER_SIZE, "Echo: %s", buffer);
        
        // Send response back to client
        if (sendto(server_fd, response, strlen(response), 0, 
                  (struct sockaddr *)&client_addr, client_len) < 0) {
            perror("Sendto failed");
        } else {
            printf("Sent response to %s:%d: %s\n", 
                   inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), response);
        }
    }
    
    printf("Server shutting down\n");
    
    // Close the socket
    close(server_fd);
    
    return 0;
}