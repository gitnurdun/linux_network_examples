/*
 * Raw Socket Example
 * 
 * This example demonstrates how to use raw sockets to implement custom network
 * protocols. Raw sockets allow direct access to lower-level network protocols
 * like IP, ICMP, etc., bypassing the normal transport layer (TCP/UDP).
 * 
 * NOTE: This example requires root privileges to run because raw sockets
 * are restricted to privileged processes for security reasons.
 * 
 * Concepts covered:
 * - Creating raw sockets
 * - Constructing custom IP headers
 * - Sending and receiving raw packets
 * - Calculating checksums for IP headers
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/ip.h> // IP header structure
#include <arpa/inet.h>  // Internet operations

#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data

// Function to calculate IP header checksum
unsigned short checksum(unsigned short *buf, int nwords) {
    unsigned long sum;
    for (sum = 0; nwords > 0; nwords--) {
        sum += *buf++;
    }
    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);
    return (unsigned short)(~sum);
}

int main() {
    int sock;                         // Socket file descriptor
    struct sockaddr_in dest_addr;     // Destination address structure
    char buffer[BUFFER_SIZE] = {0};   // Buffer for packet data
    char *data = "Custom protocol data"; // Custom data to send
    
    // Create raw socket
    // AF_INET: IPv4 Internet protocols
    // SOCK_RAW: Raw protocol interface
    // IPPROTO_RAW: Raw IP packets
    sock = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);
    if (sock < 0) {
        perror("Socket creation error (requires root privileges)");
        exit(EXIT_FAILURE);
    }
    
    // Configure destination address structure
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = 0;  // Not used for raw sockets
    dest_addr.sin_addr.s_addr = inet_addr("127.0.0.1");  // Destination IP
    
    // Construct IP header
    struct iphdr *iph = (struct iphdr *)buffer;
    
    // IP header fields
    iph->ihl = 5;                    // Header length (5 * 4 = 20 bytes)
    iph->version = 4;                // IPv4
    iph->tos = 0;                    // Type of service
    iph->tot_len = sizeof(struct iphdr) + strlen(data);  // Total length
    iph->id = htonl(54321);          // Identification
    iph->frag_off = 0;               // Fragment offset
    iph->ttl = 64;                   // Time to live
    iph->protocol = IPPROTO_RAW;     // Protocol (custom)
    iph->check = 0;                  // Checksum (0 before calculation)
    iph->saddr = inet_addr("127.0.0.1");  // Source IP
    iph->daddr = dest_addr.sin_addr.s_addr;  // Destination IP
    
    // Calculate IP header checksum
    iph->check = checksum((unsigned short *)buffer, iph->ihl * 2);
    
    // Copy data after IP header
    memcpy(buffer + sizeof(struct iphdr), data, strlen(data));
    
    // Send packet
    int packet_len = sizeof(struct iphdr) + strlen(data);
    if (sendto(sock, buffer, packet_len, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr)) < 0) {
        perror("Sendto failed");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Raw packet sent successfully\n");
    printf("Packet size: %d bytes\n", packet_len);
    printf("Data: %s\n", data);
    
    // Close the socket
    close(sock);
    
    return 0;
}