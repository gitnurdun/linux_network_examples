/*
 * Connectionless Protocol Client Example
 * 
 * This example demonstrates a client using connectionless protocols (UDP).
 * Connectionless protocols don't establish a connection before sending data,
 * which makes them faster but less reliable than connection-oriented protocols.
 * 
 * Concepts covered:
 * - Creating and using UDP sockets
 * - Sending and receiving data without connection establishment
 * - Handling packet loss and ordering issues
 * - Proper error handling for connectionless communication
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations

#define SERVER_IP "127.0.0.1"  // IP address of the server
#define SERVER_PORT 8090       // Port number of the server
#define BUFFER_SIZE 1024       // Size of the buffer for sending/receiving data

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};
    
    printf("Connectionless Protocol Client\n");
    printf("=============================\n");
    
    // Create UDP socket
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }
    
    // Configure server address
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Send multiple messages to server
    for (int i = 1; i <= 5; i++) {
        char message[BUFFER_SIZE];
        snprintf(message, BUFFER_SIZE, "Message #%d from connectionless client", i);
        
        printf("Sending: %s\n", message);
        
        // Send message to server
        if (sendto(sock, message, strlen(message), 0, 
                  (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("Sendto failed");
            continue;
        }
        
        // Receive response from server
        socklen_t len = sizeof(serv_addr);
        int valread = recvfrom(sock, buffer, BUFFER_SIZE, 0, 
                              (struct sockaddr *)&serv_addr, &len);
        
        if (valread < 0) {
            perror("Recvfrom failed");
        } else {
            buffer[valread] = '\0';
            printf("Received: %s\n", buffer);
        }
        
        sleep(1);  // Wait 1 second between messages
    }
    
    // Send a special "quit" message to signal server to stop
    char *quit_msg = "QUIT";
    if (sendto(sock, quit_msg, strlen(quit_msg), 0, 
              (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Sendto failed");
    }
    
    printf("Client finished\n");
    
    // Close the socket
    close(sock);
    
    return 0;
}