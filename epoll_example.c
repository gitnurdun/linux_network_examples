/*
 * epoll() Example
 * 
 * This example demonstrates how to use epoll() for high-performance I/O multiplexing.
 * epoll() is Linux-specific and more efficient than select() and poll() for handling
 * large numbers of file descriptors.
 * 
 * Concepts covered:
 * - Creating an epoll instance with epoll_create1()
 * - Adding file descriptors to the epoll set with epoll_ctl()
 * - Waiting for events with epoll_wait()
 * - Handling EPOLLIN, EPOLLOUT, EPOLLERR, and EPOLLHUP events
 * - Proper error handling and resource cleanup
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <sys/epoll.h>  // epoll() functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations
#include <fcntl.h>      // File control options
#include <errno.h>      // Error number definitions

#define PORT 8084       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data
#define MAX_EVENTS 10    // Maximum number of events to handle at once

// Function to set a socket to non-blocking mode
int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        return -1;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int main() {
    int server_fd;                    // Server socket file descriptor
    struct sockaddr_in address;       // Server address structure
    int opt = 1;                      // Socket option value
    int addrlen = sizeof(address);    // Size of address structure
    char buffer[BUFFER_SIZE];         // Buffer for receiving data
    
    // Create epoll instance
    int epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        perror("Epoll create failed");
        exit(EXIT_FAILURE);
    }
    
    // Create server socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed");
        close(epoll_fd);
        exit(EXIT_FAILURE);
    }
    
    // Set server socket to non-blocking mode
    if (set_nonblocking(server_fd) < 0) {
        perror("Failed to set server socket to non-blocking");
        close(server_fd);
        close(epoll_fd);
        exit(EXIT_FAILURE);
    }
    
    // Set socket options
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("Setsockopt failed");
        close(server_fd);
        close(epoll_fd);
        exit(EXIT_FAILURE);
    }
    
    // Configure server address structure
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    // Bind the socket to the specified address and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        close(epoll_fd);
        exit(EXIT_FAILURE);
    }
    
    // Start listening for connections
    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        close(server_fd);
        close(epoll_fd);
        exit(EXIT_FAILURE);
    }
    
    // Add server socket to epoll
    struct epoll_event ev;
    ev.events = EPOLLIN;  // Monitor for incoming connections
    ev.data.fd = server_fd;
    
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev) == -1) {
        perror("Epoll_ctl failed for server socket");
        close(server_fd);
        close(epoll_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Server listening on port %d\n", PORT);
    printf("Use epoll() to handle multiple connections\n");
    
    // Event array for epoll_wait
    struct epoll_event events[MAX_EVENTS];
    
    // Main server loop
    while (1) {
        // Wait for events
        int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            perror("Epoll_wait failed");
            break;
        }
        
        // Process events
        for (int i = 0; i < nfds; i++) {
            // Check for errors
            if (events[i].events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)) {
                if (events[i].data.fd == server_fd) {
                    // Error on server socket
                    printf("Error on server socket\n");
                    exit(EXIT_FAILURE);
                } else {
                    // Error on client socket
                    printf("Error on client socket %d\n", events[i].data.fd);
                    close(events[i].data.fd);
                    continue;
                }
            }
            
            // Check for activity on server socket (new connection)
            if (events[i].data.fd == server_fd) {
                while (1) {  // Accept all pending connections
                    int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
                    
                    if (new_socket == -1) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            // No more pending connections
                            break;
                        } else {
                            perror("Accept error");
                            break;
                        }
                    }
                    
                    printf("New connection: socket fd is %d, IP is %s, port is %d\n",
                           new_socket, inet_ntoa(address.sin_addr), ntohs(address.sin_port));
                    
                    // Set new socket to non-blocking mode
                    if (set_nonblocking(new_socket) < 0) {
                        perror("Failed to set new socket to non-blocking");
                        close(new_socket);
                        continue;
                    }
                    
                    // Add new socket to epoll
                    ev.events = EPOLLIN | EPOLLET;  // Edge-triggered mode
                    ev.data.fd = new_socket;
                    
                    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, new_socket, &ev) == -1) {
                        perror("Epoll_ctl failed for new socket");
                        close(new_socket);
                        continue;
                    }
                    
                    printf("Added new socket %d to epoll\n", new_socket);
                }
            }
            // Check for activity on client sockets (data from clients)
            else {
                int sd = events[i].data.fd;
                
                // In edge-triggered mode, we need to read all available data
                while (1) {
                    int valread = read(sd, buffer, BUFFER_SIZE);
                    
                    if (valread == -1) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            // No more data available
                            break;
                        } else {
                            perror("Read error");
                            close(sd);
                            epoll_ctl(epoll_fd, EPOLL_CTL_DEL, sd, NULL);
                            break;
                        }
                    } else if (valread == 0) {
                        // Client disconnected
                        getpeername(sd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
                        printf("Client disconnected: IP %s, port %d\n",
                               inet_ntoa(address.sin_addr), ntohs(address.sin_port));
                        
                        // Close the socket and remove from epoll
                        close(sd);
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, sd, NULL);
                        break;
                    } else {
                        // Process the data received from client
                        buffer[valread] = '\0';  // Null-terminate the string
                        printf("Received message from client: %s\n", buffer);
                        
                        // Echo the message back to client
                        if (send(sd, buffer, strlen(buffer), 0) < 0) {
                            perror("Send failed");
                            close(sd);
                            epoll_ctl(epoll_fd, EPOLL_CTL_DEL, sd, NULL);
                            break;
                        }
                    }
                }
            }
        }
    }
    
    // Close sockets
    close(server_fd);
    close(epoll_fd);
    
    return 0;
}