#include "../include/sandbox.h"
#include "../include/security_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int program_terminated = 0;

static void terminate_program(const char* reason) {
    printf("[SECURITY] Program terminated: %s\n", reason);
    program_terminated = 1;
}

// Secure file operations
int secure_CreateFileA(const char* filename, int access, int share, void* security, int creation, int flags, void* template) {
    security_result_t* result = check_file_operation(filename, access);
    
    if (!result->allowed) {
        terminate_program("Blocked file access");
        free_security_result(result);
        return -1;
    }
    
    printf("[SECURITY] File operation translated to iOS: %s\n", result->ios_equivalent);
    
    // Simulate iOS file operation
    FILE* file = fopen(result->ios_equivalent, "r");
    int handle = file ? (int)(intptr_t)file : -1;
    
    free_security_result(result);
    return handle;
}

int secure_WriteFile(int handle, const void* buffer, int bytes_to_write, int* bytes_written, void* overlapped) {
    if (buffer && is_malicious_pattern((const char*)buffer, bytes_to_write)) {
        terminate_program("Malicious data pattern detected");
        return 0;
    }
    
    printf("[SECURITY] Write operation allowed to sandbox\n");
    if (bytes_written) *bytes_written = bytes_to_write;
    return 1;
}

// Secure registry operations
int secure_RegOpenKeyExA(void* hkey, const char* subkey, int options, int access, void** result) {
    security_result_t* sec_result = check_registry_operation(subkey, access & 0x20000);
    
    if (!sec_result->allowed) {
        terminate_program("Blocked registry access");
        free_security_result(sec_result);
        return 5; // ERROR_ACCESS_DENIED
    }
    
    printf("[SECURITY] Registry operation translated to: %s\n", sec_result->ios_equivalent);
    if (result) *result = (void*)0xABCDEF00;
    
    free_security_result(sec_result);
    return 0;
}

int secure_RegSetValueExA(void* hkey, const char* value_name, int reserved, int type, const void* data, int data_size) {
    if (data && is_malicious_pattern((const char*)data, data_size)) {
        terminate_program("Malicious registry data");
        return 5;
    }
    
    printf("[SECURITY] Registry write blocked - read-only sandbox\n");
    return 5; // ERROR_ACCESS_DENIED
}

// Secure process operations
void* secure_CreateProcessA(const char* app_name, char* cmd_line, void* proc_attr, void* thread_attr, 
                           int inherit, int flags, void* env, const char* dir, void* startup, void* proc_info) {
    security_result_t* result = check_process_operation(app_name);
    
    if (!result->allowed) {
        terminate_program("Blocked process creation");
        free_security_result(result);
        return NULL;
    }
    
    free_security_result(result);
    terminate_program("Process creation not allowed in sandbox");
    return NULL;
}

// Secure memory operations
void* secure_VirtualAlloc(void* address, int size, int allocation_type, int protect) {
    security_result_t* result = check_memory_operation(address, size, protect);
    
    if (!result->allowed) {
        terminate_program("Blocked memory allocation");
        free_security_result(result);
        return NULL;
    }
    
    printf("[SECURITY] Memory allocation translated to: %s\n", result->ios_equivalent);
    void* mem = malloc(size);
    
    free_security_result(result);
    return mem;
}

// Secure network operations
int secure_socket(int family, int type, int protocol) {
    security_result_t* result = check_network_operation("network", 0);
    
    if (!result->allowed) {
        terminate_program("Network access blocked");
        free_security_result(result);
        return -1;
    }
    
    free_security_result(result);
    return -1; // Always fail in sandbox
}

int secure_connect(int socket, const void* address, int address_len) {
    terminate_program("Network connections blocked");
    return -1;
}

// iOS equivalent operations
void ios_write_to_documents(const char* filename, const void* data, int size) {
    printf("[iOS] Writing to Documents folder: %s (%d bytes)\n", filename, size);
    ios_bridge_write_file(filename, data, size);
}

// Forward declarations for iOS bridge functions
extern void ios_bridge_store_preference(const char* key, const char* value);
extern void ios_bridge_show_alert(const char* title, const char* message);
extern int ios_bridge_write_file(const char* filename, const void* data, int size);

void ios_store_user_preference(const char* key, const char* value) {
    printf("[iOS] Storing user preference: %s = %s\n", key, value);
    ios_bridge_store_preference(key, value);
}

void ios_show_alert(const char* title, const char* message) {
    printf("[iOS] Alert: %s - %s\n", title, message);
    ios_bridge_show_alert(title, message);
}

// Security check for all API calls
int is_program_terminated(void) {
    return program_terminated;
}

void reset_security_state(void) {
    program_terminated = 0;
}