/*
 * Socket Options Example
 * 
 * This example demonstrates how to configure various socket options to control
 * socket behavior. Socket options can be set at different levels (socket level,
 * IP level, TCP level, etc.) and affect how the socket operates.
 * 
 * Concepts covered:
 * - Setting socket options with setsockopt()
 * - Getting socket options with getsockopt()
 * - Common socket options and their effects
 * - Proper error handling
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family
#include <netinet/tcp.h> // TCP protocol options
#include <arpa/inet.h>  // Internet operations

int main() {
    int sock = 0;                     // Socket file descriptor
    int optval;                       // Option value
    socklen_t optlen;                 // Option length
    
    // Create a TCP socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }
    
    // Example 1: SO_REUSEADDR
    // Allows reuse of local addresses (useful for servers that restart quickly)
    optval = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
        perror("Set SO_REUSEADDR failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_REUSEADDR set successfully\n");
    
    // Verify the option was set
    optlen = sizeof(optval);
    if (getsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &optval, &optlen) < 0) {
        perror("Get SO_REUSEADDR failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_REUSEADDR value: %d\n", optval);
    
    // Example 2: SO_KEEPALIVE
    // Enables keep-alive packets for detecting broken connections
    optval = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, &optval, sizeof(optval)) < 0) {
        perror("Set SO_KEEPALIVE failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_KEEPALIVE set successfully\n");
    
    // Verify the option was set
    optlen = sizeof(optval);
    if (getsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, &optval, &optlen) < 0) {
        perror("Get SO_KEEPALIVE failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_KEEPALIVE value: %d\n", optval);
    
    // Example 3: TCP_NODELAY
    // Disables Nagle's algorithm (sends data immediately without buffering)
    optval = 1;
    if (setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof(optval)) < 0) {
        perror("Set TCP_NODELAY failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("TCP_NODELAY set successfully\n");
    
    // Verify the option was set
    optlen = sizeof(optval);
    if (getsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &optval, &optlen) < 0) {
        perror("Get TCP_NODELAY failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("TCP_NODELAY value: %d\n", optval);
    
    // Example 4: SO_RCVBUF
    // Sets the receive buffer size
    optval = 8192;  // 8KB receive buffer
    if (setsockopt(sock, SOL_SOCKET, SO_RCVBUF, &optval, sizeof(optval)) < 0) {
        perror("Set SO_RCVBUF failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_RCVBUF set to %d bytes\n", optval);
    
    // Verify the option was set
    optlen = sizeof(optval);
    if (getsockopt(sock, SOL_SOCKET, SO_RCVBUF, &optval, &optlen) < 0) {
        perror("Get SO_RCVBUF failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_RCVBUF value: %d\n", optval);
    
    // Example 5: SO_SNDBUF
    // Sets the send buffer size
    optval = 8192;  // 8KB send buffer
    if (setsockopt(sock, SOL_SOCKET, SO_SNDBUF, &optval, sizeof(optval)) < 0) {
        perror("Set SO_SNDBUF failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_SNDBUF set to %d bytes\n", optval);
    
    // Verify the option was set
    optlen = sizeof(optval);
    if (getsockopt(sock, SOL_SOCKET, SO_SNDBUF, &optval, &optlen) < 0) {
        perror("Get SO_SNDBUF failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_SNDBUF value: %d\n", optval);
    
    // Example 6: SO_LINGER
    // Controls what happens when unsent data is queued for transmission
    struct linger ling;
    ling.l_onoff = 1;   // Enable linger
    ling.l_linger = 30; // Wait up to 30 seconds for data to be sent
    
    if (setsockopt(sock, SOL_SOCKET, SO_LINGER, &ling, sizeof(ling)) < 0) {
        perror("Set SO_LINGER failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_LINGER set successfully (onoff=%d, linger=%d)\n", ling.l_onoff, ling.l_linger);
    
    // Verify the option was set
    optlen = sizeof(ling);
    if (getsockopt(sock, SOL_SOCKET, SO_LINGER, &ling, &optlen) < 0) {
        perror("Get SO_LINGER failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    printf("SO_LINGER value (onoff=%d, linger=%d)\n", ling.l_onoff, ling.l_linger);
    
    // Close the socket
    close(sock);
    
    return 0;
}