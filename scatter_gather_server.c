/*
 * Scatter-Gather I/O Server Example
 * 
 * This example demonstrates how to use scatter-gather I/O operations with
 * readv() and writev() functions. These functions allow reading into or
 * writing from multiple buffers in a single system call, which can be
 * more efficient than multiple separate calls.
 * 
 * Concepts covered:
 * - Using readv() for vectored input
 * - Using writev() for vectored output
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

#define PORT 8093       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    
    printf("Scatter-Gather I/O Server\n");
    printf("========================\n");
    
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
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Client connected: %s:%d\n", 
           inet_ntoa(address.sin_addr), ntohs(address.sin_port));
    
    // Example 1: Using readv() to receive scattered data
    printf("\n--- Receiving scattered data with readv() ---\n");
    
    // Prepare buffers to receive data
    char buf1[100];
    char buf2[200];
    char buf3[100];
    char buf4[50];
    
    // Set up iovec structures for reading
    struct iovec recv_iov[4];
    recv_iov[0].iov_base = buf1;
    recv_iov[0].iov_len = sizeof(buf1) - 1;
    
    recv_iov[1].iov_base = buf2;
    recv_iov[1].iov_len = sizeof(buf2) - 1;
    
    recv_iov[2].iov_base = buf3;
    recv_iov[2].iov_len = sizeof(buf3) - 1;
    
    recv_iov[3].iov_base = buf4;
    recv_iov[3].iov_len = sizeof(buf4) - 1;
    
    // Receive scattered data using readv()
    ssize_t bytes_received = readv(new_socket, recv_iov, 4);
    if (bytes_received < 0) {
        perror("readv failed");
        close(new_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Received %zd bytes using readv()\n", bytes_received);
    
    // Null-terminate the buffers for printing
    buf1[recv_iov[0].iov_len] = '\0';
    buf2[recv_iov[1].iov_len] = '\0';
    buf3[recv_iov[2].iov_len] = '\0';
    buf4[recv_iov[3].iov_len] = '\0';
    
    printf("Buffer 1: %s\n", buf1);
    printf("Buffer 2: %s\n", buf2);
    printf("Buffer 3: %s\n", buf3);
    printf("Buffer 4: %s\n", buf4);
    
    // Example 2: Using writev() to send gathered data
    printf("\n--- Sending gathered data with writev() ---\n");
    
    // Prepare response data in multiple buffers
    char response1[] = "Response part 1: ";
    char response2[] = "This data is sent ";
    char response3[] = "in multiple buffers ";
    char response4[] = "using writev()\n";
    
    // Set up iovec structures for writing
    struct iovec send_iov[4];
    send_iov[0].iov_base = response1;
    send_iov[0].iov_len = strlen(response1);
    
    send_iov[1].iov_base = response2;
    send_iov[1].iov_len = strlen(response2);
    
    send_iov[2].iov_base = response3;
    send_iov[2].iov_len = strlen(response3);
    
    send_iov[3].iov_base = response4;
    send_iov[3].iov_len = strlen(response4);
    
    // Send gathered data using writev()
    ssize_t bytes_sent = writev(new_socket, send_iov, 4);
    if (bytes_sent < 0) {
        perror("writev failed");
        close(new_socket);
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Sent %zd bytes using writev()\n", bytes_sent);
    printf("Data sent: %s%s%s%s", response1, response2, response3, response4);
    
    // Wait for quit message from client
    printf("\n--- Waiting for quit message ---\n");
    
    char quit_buffer[BUFFER_SIZE];
    int valread = read(new_socket, quit_buffer, BUFFER_SIZE);
    
    if (valread > 0) {
        quit_buffer[valread] = '\0';
        printf("Received from client: %s", quit_buffer);
        
        if (strncmp(quit_buffer, "QUIT", 4) == 0) {
            printf("Client requested to quit\n");
        }
    }
    
    printf("Server finished handling client\n");
    
    // Close sockets
    close(new_socket);
    close(server_fd);
    
    return 0;
}
