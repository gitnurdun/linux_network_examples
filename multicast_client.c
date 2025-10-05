/*
 * Multicast Client Example
 * 
 * This example demonstrates how to create a multicast client that can receive
 * messages sent to a multicast group. Multicast allows one-to-many communication
 * where a single sender can send data to multiple receivers simultaneously.
 * 
 * Concepts covered:
 * - Creating UDP sockets for multicast
 * - Joining multicast groups with IP_ADD_MEMBERSHIP
 * - Receiving multicast messages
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
#define BUFFER_SIZE 1024             // Size of the buffer for receiving data

int main() {
    int sock;                         // Socket file descriptor
    struct sockaddr_in local_addr;    // Local address structure
    struct ip_mreq mreq;              // Multicast group membership
    char buffer[BUFFER_SIZE];         // Buffer for receiving data
    
    // Create UDP socket
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }
    
    // Allow multiple processes to bind to the same port
    int reuse = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("Setsockopt SO_REUSEADDR failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Configure local address structure
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons(MULTICAST_PORT);
    local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    
    // Bind the socket to the local address
    if (bind(sock, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0) {
        perror("Bind failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Configure multicast group membership
    mreq.imr_multiaddr.s_addr = inet_addr(MULTICAST_GROUP);
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);
    
    // Join multicast group
    if (setsockopt(sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
        perror("Setsockopt IP_ADD_MEMBERSHIP failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Multicast client listening on group %s port %d\n", MULTICAST_GROUP, MULTICAST_PORT);
    
    // Receive messages from multicast group
    while (1) {
        struct sockaddr_in sender_addr;
        socklen_t sender_len = sizeof(sender_addr);
        
        int valread = recvfrom(sock, buffer, BUFFER_SIZE, 0, 
                              (struct sockaddr *)&sender_addr, &sender_len);
        
        if (valread < 0) {
            perror("Recvfrom failed");
            break;
        }
        
        buffer[valread] = '\0';  // Null-terminate the string
        printf("Received multicast message from %s: %s\n", 
               inet_ntoa(sender_addr.sin_addr), buffer);
    }
    
    // Leave multicast group
    if (setsockopt(sock, IPPROTO_IP, IP_DROP_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
        perror("Setsockopt IP_DROP_MEMBERSHIP failed");
    }
    
    // Close the socket
    close(sock);
    
    return 0;
}