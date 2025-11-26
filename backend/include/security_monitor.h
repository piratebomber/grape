#ifndef SECURITY_MONITOR_H
#define SECURITY_MONITOR_H

#include <stdint.h>

typedef enum {
    THREAT_NONE = 0,
    THREAT_FILE_ACCESS,
    THREAT_NETWORK,
    THREAT_REGISTRY_MODIFY,
    THREAT_PROCESS_INJECT,
    THREAT_MEMORY_EXEC,
    THREAT_SYSTEM_MODIFY
} threat_level_t;

typedef struct {
    int allowed;
    threat_level_t threat;
    char* ios_equivalent;
} security_result_t;

security_result_t* check_file_operation(const char* path, int access_flags);
security_result_t* check_registry_operation(const char* key, int write_access);
security_result_t* check_process_operation(const char* process_name);
security_result_t* check_network_operation(const char* address, int port);
security_result_t* check_memory_operation(void* address, int size, int flags);
void free_security_result(security_result_t* result);
int is_malicious_pattern(const char* data, size_t length);

#endif