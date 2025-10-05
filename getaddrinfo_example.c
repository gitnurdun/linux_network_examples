/*
 * getaddrinfo() Example
 * 
 * This example demonstrates how to use getaddrinfo() for hostname and service
 * name resolution. getaddrinfo() is the modern, protocol-independent way to
 * resolve hostnames and services to socket addresses.
 * 
 * Concepts covered:
 * - Using getaddrinfo() for name resolution
 * - Configuring addrinfo hints structure
 * - Iterating through address results
 * - Creating sockets from resolved addresses
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netdb.h>      // Network database operations
#include <arpa/inet.h>  // Internet operations

int main() {
    struct addrinfo hints, *result, *rp;  // Address information structures
    int sock;                             // Socket file descriptor
    const char *hostname = "google.com";  // Hostname to resolve
    const char *service = "80";           // Service/port to use
    
    // Configure hints structure
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;    // Allow IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM; // TCP socket
    hints.ai_flags = 0;             // No special flags
    hints.ai_protocol = 0;          // Any protocol
    
    // Resolve hostname and service
    int status = getaddrinfo(hostname, service, &hints, &result);
    if (status != 0) {
        fprintf(stderr, "getaddrinfo error: %s\n", gai_strerror(status));
        exit(EXIT_FAILURE);
    }
    
    printf("Resolved addresses for %s:%s\n", hostname, service);
    
    // Iterate through the address results
    for (rp = result; rp != NULL; rp = rp->ai_next) {
        // Print address information
        char ip_str[INET6_ADDRSTRLEN];
        void *addr;
        const char *ipver;
        
        // Get the pointer to the address itself,
        // different fields in IPv4 and IPv6:
        if (rp->ai_family == AF_INET) { // IPv4
            struct sockaddr_in *ipv4 = (struct sockaddr_in *)rp->ai_addr;
            addr = &(ipv4->sin_addr);
            ipver = "IPv4";
        } else { // IPv6
            struct sockaddr_in6 *ipv6 = (struct sockaddr_in6 *)rp->ai_addr;
            addr = &(ipv6->sin6_addr);
            ipver = "IPv6";
        }
        
        // Convert the IP to a string and print it:
        inet_ntop(rp->ai_family, addr, ip_str, sizeof(ip_str));
        printf("  %s: %s\n", ipver, ip_str);
        
        // Create socket from this address
        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == -1) {
            perror("Socket creation failed");
            continue;
        }
        
        printf("  Socket created successfully (fd: %d)\n", sock);
        
        // Close the socket
        close(sock);
    }
    
    // Free the address information
    freeaddrinfo(result);
    
    // Example 2: Reverse lookup (IP to hostname)
    printf("\nReverse lookup example:\n");
    
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    inet_pton(AF_INET, "8.8.8.8", &addr.sin_addr);
    
    char hostname_buf[NI_MAXHOST];
    char service_buf[NI_MAXSERV];
    
    status = getnameinfo((struct sockaddr *)&addr, sizeof(addr), 
                        hostname_buf, sizeof(hostname_buf),
                        service_buf, sizeof(service_buf),
                        0);  // No flags
    
    if (status == 0) {
        printf("IP 8.8.8.8 resolves to hostname: %s\n", hostname_buf);
        printf("Port 80 resolves to service: %s\n", service_buf);
    } else {
        fprintf(stderr, "getnameinfo error: %s\n", gai_strerror(status));
    }
    
    return 0;
}