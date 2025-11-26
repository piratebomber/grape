#include "../include/extended_win32_api.h"
#include "../include/security_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern security_result_t* intelligent_check_network_operation(const char* address, int port);

static int socket_counter = 100;

int WSAStartup(int version, void* wsa_data) {
    printf("[NET] WSAStartup: version=0x%04X\n", version);
    return ios_network_init();
}

int WSACleanup(void) {
    printf("[NET] WSACleanup\n");
    return ios_network_cleanup();
}

int socket(int family, int type, int protocol) {
    printf("[NET] socket: family=%d, type=%d, protocol=%d\n", family, type, protocol);
    
    // Allow socket creation but sandbox it
    int sock_id = ++socket_counter;
    ios_create_socket(sock_id, family, type, protocol);
    return sock_id;
}

int connect(int socket, void* addr, int addr_len) {
    SOCKADDR_IN* sockaddr = (SOCKADDR_IN*)addr;
    
    if (sockaddr && addr_len >= sizeof(SOCKADDR_IN)) {
        char ip_str[16];
        unsigned long ip = sockaddr->sin_addr.s_addr;
        snprintf(ip_str, sizeof(ip_str), "%lu.%lu.%lu.%lu", 
                ip & 0xFF, (ip >> 8) & 0xFF, (ip >> 16) & 0xFF, (ip >> 24) & 0xFF);
        
        int port = ntohs(sockaddr->sin_port);
        
        security_result_t* result = intelligent_check_network_operation(ip_str, port);
        
        if (!result->allowed) {
            printf("[SECURITY] Network connection blocked: %s:%d\n", ip_str, port);
            free_security_result(result);
            return -1;
        }
        
        printf("[NET] Connect allowed: %s:%d\n", ip_str, port);
        int success = ios_connect_socket(socket, ip_str, port);
        
        free_security_result(result);
        return success;
    }
    
    return -1;
}

int send(int socket, const void* buf, int len, int flags) {
    printf("[NET] Send: socket=%d, len=%d\n", socket, len);
    
    // Check for malicious data patterns
    if (buf && is_malicious_pattern((const char*)buf, len)) {
        printf("[SECURITY] Malicious data blocked in send\n");
        return -1;
    }
    
    return ios_send_data(socket, buf, len);
}

int recv(int socket, void* buf, int len, int flags) {
    printf("[NET] Recv: socket=%d, len=%d\n", socket, len);
    
    int received = ios_recv_data(socket, buf, len);
    
    // Scan received data for threats
    if (received > 0 && buf && is_malicious_pattern((const char*)buf, received)) {
        printf("[SECURITY] Malicious data detected in recv\n");
        return -1;
    }
    
    return received;
}

int bind(int socket, void* addr, int addr_len) {
    SOCKADDR_IN* sockaddr = (SOCKADDR_IN*)addr;
    
    if (sockaddr) {
        int port = ntohs(sockaddr->sin_port);
        
        // Block privileged ports
        if (port < 1024) {
            printf("[SECURITY] Privileged port blocked: %d\n", port);
            return -1;
        }
        
        printf("[NET] Bind: socket=%d, port=%d\n", socket, port);
        return ios_bind_socket(socket, port);
    }
    
    return -1;
}

int listen(int socket, int backlog) {
    printf("[NET] Listen: socket=%d, backlog=%d\n", socket, backlog);
    return ios_listen_socket(socket, backlog);
}

int closesocket(int socket) {
    printf("[NET] Close: socket=%d\n", socket);
    return ios_close_socket(socket);
}

// iOS networking bridge functions
extern int ios_network_init(void);
extern int ios_network_cleanup(void);
extern int ios_create_socket(int sock_id, int family, int type, int protocol);
extern int ios_connect_socket(int socket, const char* address, int port);
extern int ios_send_data(int socket, const void* data, int len);
extern int ios_recv_data(int socket, void* buffer, int len);
extern int ios_bind_socket(int socket, int port);
extern int ios_listen_socket(int socket, int backlog);
extern int ios_close_socket(int socket);