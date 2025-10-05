/*
 * Byte Order Conversion Example
 * 
 * This example demonstrates how to handle byte order conversions between
 * host and network byte order. Network protocols use big-endian byte order,
 * but different hosts may use different byte orders (little-endian or big-endian).
 * 
 * Concepts covered:
 * - Converting between host and network byte order
 * - Using htons(), htonl(), ntohs(), ntohl()
 * - Manual byte order conversion
 * - Detecting host byte order
 * - Proper handling of multi-byte data
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <stdint.h>     // Fixed-width integer types
#include <arpa/inet.h>  // Network byte order functions

// Function to detect host byte order
int get_host_byte_order() {
    uint16_t test = 0x1234;
    uint8_t *ptr = (uint8_t *)&test;
    
    if (ptr[0] == 0x34) {
        return 0;  // Little-endian
    } else {
        return 1;  // Big-endian
    }
}

// Function to manually convert 16-bit value from host to network byte order
uint16_t manual_htons(uint16_t hostshort) {
    if (get_host_byte_order() == 1) {
        // Host is already big-endian (same as network order)
        return hostshort;
    } else {
        // Host is little-endian, need to swap bytes
        return ((hostshort & 0x00FF) << 8) | ((hostshort & 0xFF00) >> 8);
    }
}

// Function to manually convert 32-bit value from host to network byte order
uint32_t manual_htonl(uint32_t hostlong) {
    if (get_host_byte_order() == 1) {
        // Host is already big-endian (same as network order)
        return hostlong;
    } else {
        // Host is little-endian, need to swap bytes
        return ((hostlong & 0x000000FF) << 24) |
               ((hostlong & 0x0000FF00) << 8)  |
               ((hostlong & 0x00FF0000) >> 8)  |
               ((hostlong & 0xFF000000) >> 24);
    }
}

int main() {
    // Detect and display host byte order
    printf("Host byte order: %s-endian\n", 
           get_host_byte_order() ? "big" : "little");
    
    // Example 1: 16-bit conversions
    uint16_t host_short = 0x1234;
    uint16_t network_short = htons(host_short);
    uint16_t back_to_host_short = ntohs(network_short);
    
    printf("\n16-bit conversions:\n");
    printf("  Host value:     0x%04X\n", host_short);
    printf("  Network value:  0x%04X\n", network_short);
    printf("  Back to host:   0x%04X\n", back_to_host_short);
    
    // Example 2: 32-bit conversions
    uint32_t host_long = 0x12345678;
    uint32_t network_long = htonl(host_long);
    uint32_t back_to_host_long = ntohl(network_long);
    
    printf("\n32-bit conversions:\n");
    printf("  Host value:     0x%08X\n", host_long);
    printf("  Network value:  0x%08X\n", network_long);
    printf("  Back to host:   0x%08X\n", back_to_host_long);
    
    // Example 3: Manual conversions
    uint16_t manual_network_short = manual_htons(host_short);
    uint32_t manual_network_long = manual_htonl(host_long);
    
    printf("\nManual conversions:\n");
    printf("  Manual 16-bit:  0x%04X (should match 0x%04X)\n", 
           manual_network_short, network_short);
    printf("  Manual 32-bit:  0x%08X (should match 0x%08X)\n", 
           manual_network_long, network_long);
    
    // Example 4: Practical usage in network programming
    printf("\nPractical usage example:\n");
    
    // Simulate a TCP header with port numbers
    struct {
        uint16_t source_port;
        uint16_t dest_port;
        uint32_t seq_num;
        uint32_t ack_num;
    } tcp_header;
    
    // Fill header with host values
    tcp_header.source_port = 8080;     // HTTP alternate
    tcp_header.dest_port = 12345;      // Random destination port
    tcp_header.seq_num = 0x11111111;   // Sequence number
    tcp_header.ack_num = 0x22222222;   // Acknowledgment number
    
    printf("  Before network conversion:\n");
    printf("    Source port: %u\n", tcp_header.source_port);
    printf("    Dest port:   %u\n", tcp_header.dest_port);
    printf("    Seq number:  0x%08X\n", tcp_header.seq_num);
    printf("    Ack number:  0x%08X\n", tcp_header.ack_num);
    
    // Convert to network byte order (as would be done before sending)
    tcp_header.source_port = htons(tcp_header.source_port);
    tcp_header.dest_port = htons(tcp_header.dest_port);
    tcp_header.seq_num = htonl(tcp_header.seq_num);
    tcp_header.ack_num = htonl(tcp_header.ack_num);
    
    printf("  After network conversion:\n");
    printf("    Source port: 0x%04X\n", tcp_header.source_port);
    printf("    Dest port:   0x%04X\n", tcp_header.dest_port);
    printf("    Seq number:  0x%08X\n", tcp_header.seq_num);
    printf("    Ack number:  0x%08X\n", tcp_header.ack_num);
    
    // Convert back to host byte order (as would be done after receiving)
    tcp_header.source_port = ntohs(tcp_header.source_port);
    tcp_header.dest_port = ntohs(tcp_header.dest_port);
    tcp_header.seq_num = ntohl(tcp_header.seq_num);
    tcp_header.ack_num = ntohl(tcp_header.ack_num);
    
    printf("  Back to host order:\n");
    printf("    Source port: %u\n", tcp_header.source_port);
    printf("    Dest port:   %u\n", tcp_header.dest_port);
    printf("    Seq number:  0x%08X\n", tcp_header.seq_num);
    printf("    Ack number:  0x%08X\n", tcp_header.ack_num);
    
    return 0;
}