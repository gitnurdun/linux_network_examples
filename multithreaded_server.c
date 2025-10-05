/*
 * Multithreaded Server Example
 * 
 * This example demonstrates how to create a multithreaded server that can handle
 * multiple clients concurrently using pthreads. Each client connection is handled
 * in a separate thread, allowing the server to process multiple clients simultaneously.
 * 
 * Concepts covered:
 * - Creating threads with pthread_create()
 * - Passing data to threads
 * - Synchronizing threads with mutexes
 * - Proper thread cleanup with pthread_join()
 * - Handling concurrent access to shared resources
 */

#include <stdio.h>      // Standard I/O functions
#include <stdlib.h>     // Standard library functions
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API
#include <sys/socket.h> // Socket functions
#include <netinet/in.h> // Internet address family
#include <arpa/inet.h>  // Internet operations
#include <pthread.h>    // POSIX threads

#define PORT 8086       // Port number to listen on
#define BUFFER_SIZE 1024 // Size of the buffer for sending/receiving data
#define MAX_CLIENTS 10   // Maximum number of clients

// Structure to pass data to threads
typedef struct {
    int socket_fd;
    struct sockaddr_in address;
} client_data_t;

// Global mutex for protecting shared resources
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// Global counter for client connections
int client_count = 0;

// Function to handle client connections (thread function)
void* handle_client(void* arg) {
    client_data_t* client_data = (client_data_t*)arg;
    int client_socket = client_data->socket_fd;
    struct sockaddr_in client_addr = client_data->address;
    
    // Free the allocated memory for client_data
    free(client_data);
    
    // Increment client count (protected by mutex)
    pthread_mutex_lock(&mutex);
    client_count++;
    int my_client_id = client_count;
    pthread_mutex_unlock(&mutex);
    
    printf("Thread %ld: Handling client %d (IP: %s, Port: %d)\n",
           pthread_self(), my_client_id,
           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    
    // Send welcome message to client
    char welcome_msg[BUFFER_SIZE];
    snprintf(welcome_msg, BUFFER_SIZE, "Welcome! You are client #%d\n", my_client_id);
    
    if (send(client_socket, welcome_msg, strlen(welcome_msg), 0) < 0) {
        perror("Send welcome message failed");
        close(client_socket);
        return NULL;
    }
    
    // Client communication loop
    char buffer[BUFFER_SIZE];
    while (1) {
        // Receive message from client
        int valread = read(client_socket, buffer, BUFFER_SIZE);
        
        if (valread == 0) {
            // Client disconnected
            printf("Thread %ld: Client %d disconnected\n", pthread_self(), my_client_id);
            break;
        } else if (valread < 0) {
            perror("Read error");
            break;
        } else {
            // Process the data received from client
            buffer[valread] = '\0';  // Null-terminate the string
            printf("Thread %ld: Received message from client %d: %s", 
                   pthread_self(), my_client_id, buffer);
            
            // Echo the message back to client
            if (send(client_socket, buffer, strlen(buffer), 0) < 0) {
                perror("Send failed");
                break;
            }
        }
    }
    
    // Close the client socket
    close(client_socket);
    
    printf("Thread %ld: Finished handling client %d\n", pthread_self(), my_client_id);
    
    return NULL;
}

int main() {
    int server_fd;                    // Server socket file descriptor
    struct sockaddr_in address;       // Server address structure
    int opt = 1;                      // Socket option value
    int addrlen = sizeof(address);    // Size of address structure
    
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
    
    // Configure server address structure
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
    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    
    printf("Multithreaded server listening on port %d\n", PORT);
    printf("Each client will be handled in a separate thread\n");
    
    // Main server loop
    while (1) {
        // Accept a connection from a client
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        
        if (new_socket < 0) {
            perror("Accept error");
            continue;
        }
        
        printf("New connection: socket fd is %d, IP is %s, port is %d\n",
               new_socket, inet_ntoa(address.sin_addr), ntohs(address.sin_port));
        
        // Create thread to handle client
        pthread_t thread_id;
        client_data_t* client_data = malloc(sizeof(client_data_t));
        client_data->socket_fd = new_socket;
        client_data->address = address;
        
        if (pthread_create(&thread_id, NULL, handle_client, (void*)client_data) != 0) {
            perror("Thread creation failed");
            free(client_data);
            close(new_socket);
            continue;
        }
        
        // Detach the thread so its resources are automatically released when it terminates
        if (pthread_detach(thread_id) != 0) {
            perror("Thread detach failed");
        }
        
        printf("Thread %ld created to handle client\n", thread_id);
    }
    
    // Close server socket
    close(server_fd);
    
    // Destroy mutex
    pthread_mutex_destroy(&mutex);
    
    return 0;
}