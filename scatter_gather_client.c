/*
 * Scatter-Gather I/O Client Example
 * 
 * This example demonstrates how to use scatter-gather I/O operations with
 * readv() and writev() functions. These functions allow reading into or
 * writing from multiple buffers in a single system call, which can be
 * more efficient than multiple separate calls.
 * 
 * Concepts covered:
 * - Using writev() for vectored output
 * - Using readv() for vectored input
 * - Setting up iovec structures
 * - Efficient data transfer with scatter-gather I/O
 * - Proper error handling
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <sys/uio.h>    // Vectored I/O operations
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations

#define SERVER_IP "127.0.0.1"  // IP address of the server
#define SERVER_PORT 8093       // Port number of the server
#define BUFFER_SIZE 1024       // Size of the buffer for sending/receiving data

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    
    printf("Scatter-Gather I/O Client\n");
    printf("========================\n");
    
    // Create TCP socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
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
    
    // Connect to server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Connected to server\n");
    
    // Example 1: Using writev() to send scattered data
    printf("\n--- Sending scattered data with writev() ---\n");
    
    // Prepare data in multiple buffers
    char header[] = "HEADER: ";
    char message[] = "This is the main message content. ";
    char footer[] = " FOOTER";
    char newline[] = "\n";
    
    // Set up iovec structures
    struct iovec iov[4];
    iov[0].iov_base = header;
    iov[0].iov_len = strlen(header);
    
    iov[1].iov_base = message;
    iov[1].iov_len = strlen(message);
    
    iov[2].iov_base = footer;
    iov[2].iov_len = strlen(footer);
    
    iov[3].iov_base = newline;
    iov[3].iov_len = strlen(newline);
    
    // Send scattered data using writev()
    ssize_t bytes_sent = writev(sock, iov, 4);
    if (bytes_sent < 0) {
        perror("writev failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Sent %zd bytes using writev()\n", bytes_sent);
    printf("Data sent: %s%s%s%s", header, message, footer, newline);
    
    // Example 2: Using readv() to receive gathered data
    printf("\n--- Receiving gathered data with readv() ---\n");
    
    // Prepare buffers to receive data
    char buf1[100];
    char buf2[200];
    char buf3[100];
    
    // Set up iovec structures for reading
    struct iovec recv_iov[3];
    recv_iov[0].iov_base = buf1;
    recv_iov[0].iov_len = sizeof(buf1) - 1;
    
    recv_iov[1].iov_base = buf2;
    recv_iov[1].iov_len = sizeof(buf2) - 1;
    
    recv_iov[2].iov_base = buf3;
    recv_iov[2].iov_len = sizeof(buf3) - 1;
    
    // Receive gathered data using readv()
    ssize_t bytes_received = readv(sock, recv_iov, 3);
    if (bytes_received < 0) {
        perror("readv failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Received %zd bytes using readv()\n", bytes_received);
    
    // Null-terminate the buffers for printing
    buf1[recv_iov[0].iov_len] = '\0';
    buf2[recv_iov[1].iov_len] = '\0';
    buf3[recv_iov[2].iov_len] = '\0';
    
    printf("Buffer 1: %s\n", buf1);
    printf("Buffer 2: %s\n", buf2);
    printf("Buffer 3: %s\n", buf3);
    
    // Send quit message
    char *quit_msg = "QUIT\n";
    if (send(sock, quit_msg, strlen(quit_msg), 0) < 0) {
        perror("Send quit message failed");
    }
    
    printf("\nClient finished\n");
    
    // Close the socket
    close(sock);
    
    return 0;
}