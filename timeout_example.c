/*
 * Timeout Handling Example
 * 
 * This example demonstrates various ways to implement timeout handling in
 * network programming. Timeouts are essential for preventing blocking
 * operations from hanging indefinitely.
 * 
 * Concepts covered:
 * - Using setsockopt() with SO_RCVTIMEO and SO_SNDTIMEO
 * - Using select() with timeout for I/O multiplexing
 * - Using alarm() and signal handlers for timeout
 * - Proper error handling for timeout conditions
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
#include <time.h>       // Time functions
#include <fcntl.h>      // File control options

#define SERVER_IP "127.0.0.1"  // IP address of the server
#define SERVER_PORT 8089       // Port number of the server
#define BUFFER_SIZE 1024       // Size of the buffer for sending/receiving data

// Global flag for alarm timeout
volatile sig_atomic_t alarm_triggered = 0;

// Signal handler for SIGALRM
void alarm_handler(int sig) {
    alarm_triggered = 1;
}

// Method 1: Using socket options for timeout
void socket_timeout_example() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    
    printf("=== Socket Options Timeout Example ===\n");
    
    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        return;
    }
    
    // Set receive timeout to 5 seconds
    struct timeval timeout;
    timeout.tv_sec = 5;   // 5 seconds
    timeout.tv_usec = 0;  // 0 microseconds
    
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Setsockopt SO_RCVTIMEO failed");
        close(sock);
        return;
    }
    
    // Set send timeout to 5 seconds
    if (setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Setsockopt SO_SNDTIMEO failed");
        close(sock);
        return;
    }
    
    // Configure server address
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(sock);
        return;
    }
    
    // Connect to server (this will fail since there's no server running)
    printf("Attempting to connect with timeout...\n");
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS) {
            printf("Connection timed out\n");
        } else {
            perror("Connection failed");
        }
    } else {
        printf("Connected successfully\n");
    }
    
    close(sock);
}

// Method 2: Using select() with timeout
void select_timeout_example() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    fd_set readfds;
    struct timeval timeout;
    
    printf("\n=== Select Timeout Example ===\n");
    
    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        return;
    }
    
    // Configure server address
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(sock);
        return;
    }
    
    // Set socket to non-blocking mode
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    
    // Attempt to connect
    printf("Attempting to connect with select timeout...\n");
    int conn_result = connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    
    if (conn_result < 0 && errno != EINPROGRESS) {
        perror("Connect error");
        close(sock);
        return;
    }
    
    // Use select to wait for connection with timeout
    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);
    
    // Also add write fd for connection completion
    fd_set writefds;
    FD_ZERO(&writefds);
    FD_SET(sock, &writefds);
    
    // Set timeout to 5 seconds
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    
    int activity = select(sock + 1, &readfds, &writefds, NULL, &timeout);
    
    if (activity < 0) {
        perror("Select error");
        close(sock);
        return;
    } else if (activity == 0) {
        printf("Connection timed out\n");
    } else {
        if (FD_ISSET(sock, &writefds)) {
            printf("Connected successfully\n");
        } else {
            printf("Connection failed\n");
        }
    }
    
    // Now demonstrate receive timeout with select
    printf("Attempting to receive data with select timeout...\n");
    
    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);
    
    // Set timeout to 3 seconds
    timeout.tv_sec = 3;
    timeout.tv_usec = 0;
    
    activity = select(sock + 1, &readfds, NULL, NULL, &timeout);
    
    if (activity < 0) {
        perror("Select error");
    } else if (activity == 0) {
        printf("Receive timed out\n");
    } else {
        if (FD_ISSET(sock, &readfds)) {
            char buffer[BUFFER_SIZE];
            int valread = read(sock, buffer, BUFFER_SIZE);
            if (valread < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    printf("Receive timed out\n");
                } else {
                    perror("Read error");
                }
            } else {
                printf("Received %d bytes\n", valread);
            }
        }
    }
    
    close(sock);
}

// Method 3: Using alarm() and signal handlers
void alarm_timeout_example() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    
    printf("\n=== Alarm Timeout Example ===\n");
    
    // Set up signal handler
    signal(SIGALRM, alarm_handler);
    
    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        return;
    }
    
    // Configure server address
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(sock);
        return;
    }
    
    // Set alarm for 4 seconds
    alarm_triggered = 0;
    alarm(4);
    
    printf("Attempting to connect with alarm timeout...\n");
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        if (alarm_triggered) {
            printf("Connection timed out (alarm triggered)\n");
        } else {
            perror("Connection failed");
        }
    } else {
        printf("Connected successfully\n");
    }
    
    // Cancel alarm
    alarm(0);
    
    close(sock);
}

int main() {
    printf("Timeout Handling Examples\n");
    printf("========================\n");
    
    // Run all timeout examples
    socket_timeout_example();
    select_timeout_example();
    alarm_timeout_example();
    
    printf("\nAll timeout examples completed\n");
    
    return 0;
}