/*
 * Multicast Server Example
 * 
 * This example demonstrates how to create a multicast server that can send
 * messages to a multicast group. Multicast allows one-to-many communication
 * where a single sender can send data to multiple receivers simultaneously.
 * 
 * Concepts covered:
 * - Creating UDP sockets for multicast
 * - Configuring multicast TTL with IP_MULTICAST_TTL
 * - Sending multicast messages
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations

#define MULTICAST_GROUP "239.1.1.1"  // Multicast group address
#define MULTICAST_PORT 8088          // Multicast port
#define TTL 10                       // Time-to-live for multicast packets

int main() {
    int sock;                         // Socket file descriptor
    struct sockaddr_in multicast_addr; // Multicast address structure
    char *message = "Hello from multicast server"; // Message to send
    
    // Create UDP socket
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }
    
    // Configure multicast address structure
    memset(&multicast_addr, 0, sizeof(multicast_addr));
    multicast_addr.sin_family = AF_INET;
    multicast_addr.sin_port = htons(MULTICAST_PORT);
    multicast_addr.sin_addr.s_addr = inet_addr(MULTICAST_GROUP);
    
    // Set multicast TTL (Time-to-live)
    // This controls how many network hops the packet can traverse
    int ttl = TTL;
    if (setsockopt(sock, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(ttl)) < 0) {
        perror("Setsockopt IP_MULTICAST_TTL failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Multicast server sending to group %s port %d\n", MULTICAST_GROUP, MULTICAST_PORT);
    
    // Send messages to multicast group
    for (int i = 0; i < 5; i++) {
        char buffer[256];
        snprintf(buffer, sizeof(buffer), "%s (message #%d)", message, i + 1);
        
        if (sendto(sock, buffer, strlen(buffer), 0, 
                  (struct sockaddr *)&multicast_addr, sizeof(multicast_addr)) < 0) {
            perror("Sendto failed");
            close(sock);
            exit(EXIT_FAILURE);
        }
        
        printf("Sent message: %s\n", buffer);
        sleep(2);  // Wait 2 seconds between messages
    }
    
    // Close the socket
    close(sock);
    
    return 0;
}