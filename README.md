# Linux Network Programming Examples

This repository contains comprehensive examples of Linux network programming covering various scenarios and techniques. Each example is designed to be a self-contained tutorial with detailed comments explaining the concepts.

## Examples Included

1. **TCP Client-Server** - Basic TCP communication
2. **UDP Client-Server** - Connectionless UDP communication
3. **Socket Options** - Configuring socket behavior
4. **Non-blocking I/O with select()** - Asynchronous I/O handling
5. **poll()** - Alternative to select() for handling multiple connections
6. **epoll()** - High-performance I/O multiplexing (Linux-specific)
7. **Signal Handling** - Proper signal handling with sockets
8. **Multithreaded Server** - Using pthreads for concurrent connections
9. **Multiprocess Server** - Using fork() for concurrent connections
10. **Domain Sockets** - Inter-process communication using Unix domain sockets
11. **Raw Sockets** - Custom protocol implementation
12. **Multicast** - One-to-many communication
13. **Name Resolution** - Using getaddrinfo() for hostname resolution
14. **Byte Order Conversion** - Network byte order handling
15. **Timeout Handling** - Managing timeouts in network operations
16. **Socket Buffer Management** - Controlling send/receive buffer sizes
17. **Connectionless Protocols** - Working with connectionless communication
18. **Half-close Connections** - Graceful connection termination
19. **Out-of-Band Data** - Handling urgent data
20. **Scatter-Gather I/O** - Using readv()/writev() for vectored I/O

## Compilation Instructions

To compile all examples, you can use the following commands:

```bash
# TCP Client-Server
gcc -o tcp_client tcp_client.c
gcc -o tcp_server tcp_server.c

# UDP Client-Server
gcc -o udp_client udp_client.c
gcc -o udp_server udp_server.c

# Socket Options
gcc -o socket_options socket_options.c

# Non-blocking I/O with select()
gcc -o nonblocking_select nonblocking_select.c

# poll()
gcc -o poll_example poll_example.c

# epoll()
gcc -o epoll_example epoll_example.c

# Signal Handling
gcc -o signal_handling signal_handling.c

# Multithreaded Server
gcc -o multithreaded_server multithreaded_server.c -lpthread

# Multiprocess Server
gcc -o multiprocess_server multiprocess_server.c

# Domain Sockets
gcc -o domain_socket_client domain_socket_client.c
gcc -o domain_socket_server domain_socket_server.c

# Raw Sockets (requires root privileges)
gcc -o raw_socket_example raw_socket_example.c

# Multicast
gcc -o multicast_client multicast_client.c
gcc -o multicast_server multicast_server.c

# Name Resolution
gcc -o getaddrinfo_example getaddrinfo_example.c

# Byte Order Conversion
gcc -o byte_order byte_order.c

# Timeout Handling
gcc -o timeout_example timeout_example.c

# Socket Buffer Management
gcc -o buffer_management buffer_management.c

# Connectionless Protocols
gcc -o connectionless_client connectionless_client.c
gcc -o connectionless_server connectionless_server.c

# Half-close Connections
gcc -o half_close_client half_close_client.c
gcc -o half_close_server half_close_server.c

# Out-of-Band Data
gcc -o oob_data_client oob_data_client.c
gcc -o oob_data_server oob_data_server.c

# Scatter-Gather I/O
gcc -o scatter_gather_client scatter_gather_client.c
gcc -o scatter_gather_server scatter_gather_server.c
```

Each example includes:
- Detailed comments explaining the code
- Error handling
- Proper resource cleanup