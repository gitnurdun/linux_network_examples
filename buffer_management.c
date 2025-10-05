/*
 * Socket Buffer Management Example
 * 
 * This example demonstrates how to manage socket send and receive buffers
 * for optimal network performance. Proper buffer management can significantly
 * impact the performance and behavior of network applications.
 * 
 * Concepts covered:
 * - Getting and setting socket buffer sizes
 * - Using SO_RCVBUF and SO_SNDBUF socket options
 * - Understanding the relationship between buffer size and performance
 * - Handling buffer size limitations
 * - Proper error handling
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family

#define DEFAULT_BUFFER_SIZE 1024  // Default buffer size

// Function to get socket buffer size
int get_socket_buffer_size(int sock, int optname) {
    int buffer_size;
    socklen_t len = sizeof(buffer_size);
    
    if (getsockopt(sock, SOL_SOCKET, optname, &buffer_size, &len) < 0) {
        perror("Getsockopt failed");
        return -1;
    }
    
    return buffer_size;
}

// Function to set socket buffer size
int set_socket_buffer_size(int sock, int optname, int size) {
    if (setsockopt(sock, SOL_SOCKET, optname, &size, sizeof(size)) < 0) {
        perror("Setsockopt failed");
        return -1;
    }
    
    return 0;
}

// Function to print buffer sizes
void print_buffer_sizes(int sock, const char* description) {
    int rcv_buf_size = get_socket_buffer_size(sock, SO_RCVBUF);
    int snd_buf_size = get_socket_buffer_size(sock, SO_SNDBUF);
    
    if (rcv_buf_size != -1 && snd_buf_size != -1) {
        printf("%s:\n", description);
        printf("  Receive buffer size: %d bytes\n", rcv_buf_size);
        printf("  Send buffer size:    %d bytes\n", snd_buf_size);
    }
}

int main() {
    int tcp_sock, udp_sock;
    
    printf("Socket Buffer Management Example\n");
    printf("===============================\n");
    
    // Create TCP socket
    if ((tcp_sock = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("TCP socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    // Create UDP socket
    if ((udp_sock = socket(AF_INET, SOCK_DGRAM, 0)) == 0) {
        perror("UDP socket creation failed");
        close(tcp_sock);
        exit(EXIT_FAILURE);
    }
    
    // Print default buffer sizes
    print_buffer_sizes(tcp_sock, "Default TCP socket buffer sizes");
    print_buffer_sizes(udp_sock, "Default UDP socket buffer sizes");
    
    // Example 1: Increase buffer sizes
    printf("\n--- Increasing buffer sizes ---\n");
    
    int new_rcv_buf_size = 64 * 1024;  // 64 KB
    int new_snd_buf_size = 64 * 1024;  // 64 KB
    
    // Set TCP socket buffer sizes
    if (set_socket_buffer_size(tcp_sock, SO_RCVBUF, new_rcv_buf_size) == 0 &&
        set_socket_buffer_size(tcp_sock, SO_SNDBUF, new_snd_buf_size) == 0) {
        printf("Successfully set TCP socket buffer sizes to %d bytes each\n", new_rcv_buf_size);
    }
    
    // Set UDP socket buffer sizes
    if (set_socket_buffer_size(udp_sock, SO_RCVBUF, new_rcv_buf_size) == 0 &&
        set_socket_buffer_size(udp_sock, SO_SNDBUF, new_snd_buf_size) == 0) {
        printf("Successfully set UDP socket buffer sizes to %d bytes each\n", new_rcv_buf_size);
    }
    
    // Print updated buffer sizes
    print_buffer_sizes(tcp_sock, "Updated TCP socket buffer sizes");
    print_buffer_sizes(udp_sock, "Updated UDP socket buffer sizes");
    
    // Example 2: Try to set extremely large buffer sizes
    printf("\n--- Testing large buffer sizes ---\n");
    
    int large_buf_size = 10 * 1024 * 1024;  // 10 MB
    
    printf("Attempting to set buffer sizes to %d bytes...\n", large_buf_size);
    
    if (set_socket_buffer_size(tcp_sock, SO_RCVBUF, large_buf_size) == 0) {
        printf("Successfully set TCP receive buffer to %d bytes\n", large_buf_size);
    } else {
        printf("Failed to set TCP receive buffer to %d bytes\n", large_buf_size);
    }
    
    if (set_socket_buffer_size(tcp_sock, SO_SNDBUF, large_buf_size) == 0) {
        printf("Successfully set TCP send buffer to %d bytes\n", large_buf_size);
    } else {
        printf("Failed to set TCP send buffer to %d bytes\n", large_buf_size);
    }
    
    // Print actual buffer sizes after attempting to set large sizes
    print_buffer_sizes(tcp_sock, "TCP socket buffer sizes after large size attempt");
    
    // Example 3: Demonstrate the effect of buffer size on performance
    printf("\n--- Buffer size considerations ---\n");
    
    printf("Buffer size affects network performance in several ways:\n");
    printf("1. Larger buffers can improve throughput for high-bandwidth connections\n");
    printf("2. Smaller buffers can reduce memory usage and latency\n");
    printf("3. Buffer sizes are limited by system resources and kernel parameters\n");
    printf("4. The kernel may adjust requested sizes to system limits\n");
    printf("5. Optimal buffer size depends on network conditions and application needs\n");
    
    // Example 4: Show how to get system limits
    printf("\n--- System buffer limits ---\n");
    
    // Note: These are system-dependent and may require root privileges to view/modify
    printf("System buffer limits can be viewed in:\n");
    printf("  /proc/sys/net/core/rmem_max (max receive buffer)\n");
    printf("  /proc/sys/net/core/wmem_max (max send buffer)\n");
    printf("  /proc/sys/net/ipv4/tcp_rmem (TCP receive memory)\n");
    printf("  /proc/sys/net/ipv4/tcp_wmem (TCP send memory)\n");
    
    // Close sockets
    close(tcp_sock);
    close(udp_sock);
    
    printf("\nBuffer management example completed\n");
    
    return 0;
}