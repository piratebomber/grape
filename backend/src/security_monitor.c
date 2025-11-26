#include "../include/security_monitor.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static const char* malicious_patterns[] = {
    "cmd.exe", "powershell", "regedit", "taskkill", "net.exe",
    "\\system32\\", "\\windows\\", "\\program files\\",
    "HKEY_LOCAL_MACHINE", "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
    "CreateRemoteThread", "WriteProcessMemory", "VirtualAllocEx",
    "127.0.0.1", "localhost", "0.0.0.0"
};

static security_result_t* create_result(int allowed, threat_level_t threat, const char* ios_equiv) {
    security_result_t* result = malloc(sizeof(security_result_t));
    result->allowed = allowed;
    result->threat = threat;
    result->ios_equivalent = ios_equiv ? strdup(ios_equiv) : NULL;
    return result;
}

security_result_t* check_file_operation(const char* path, int access_flags) {
    if (!path) return create_result(0, THREAT_FILE_ACCESS, NULL);
    
    // Block system directories
    if (strstr(path, "\\system32\\") || strstr(path, "\\windows\\") || 
        strstr(path, "\\program files\\") || strstr(path, "C:\\")) {
        return create_result(0, THREAT_FILE_ACCESS, NULL);
    }
    
    // Block executable access
    if (strstr(path, ".exe") || strstr(path, ".dll") || strstr(path, ".sys")) {
        return create_result(0, THREAT_FILE_ACCESS, NULL);
    }
    
    // Translate to iOS sandbox path
    char* ios_path = malloc(512);
    snprintf(ios_path, 512, "/var/mobile/Containers/Data/Application/sandbox/%s", 
             strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path);
    
    return create_result(1, THREAT_NONE, ios_path);
}

security_result_t* check_registry_operation(const char* key, int write_access) {
    if (!key) return create_result(0, THREAT_REGISTRY_MODIFY, NULL);
    
    // Block critical registry keys
    if (strstr(key, "HKEY_LOCAL_MACHINE") || 
        strstr(key, "CurrentVersion\\Run") ||
        strstr(key, "System\\CurrentControlSet")) {
        return create_result(0, THREAT_REGISTRY_MODIFY, NULL);
    }
    
    // Block write access to sensitive areas
    if (write_access && (strstr(key, "Software\\Microsoft") || strstr(key, "Windows"))) {
        return create_result(0, THREAT_REGISTRY_MODIFY, NULL);
    }
    
    // Translate to iOS UserDefaults
    return create_result(1, THREAT_NONE, "NSUserDefaults");
}

security_result_t* check_process_operation(const char* process_name) {
    if (!process_name) return create_result(0, THREAT_PROCESS_INJECT, NULL);
    
    // Block system processes
    const char* blocked_processes[] = {
        "explorer.exe", "winlogon.exe", "csrss.exe", "lsass.exe",
        "services.exe", "svchost.exe", "cmd.exe", "powershell.exe"
    };
    
    for (int i = 0; i < 8; i++) {
        if (strstr(process_name, blocked_processes[i])) {
            return create_result(0, THREAT_PROCESS_INJECT, NULL);
        }
    }
    
    return create_result(1, THREAT_NONE, "sandbox_process");
}

security_result_t* check_network_operation(const char* address, int port) {
    if (!address) return create_result(0, THREAT_NETWORK, NULL);
    
    // Block localhost and loopback
    if (strstr(address, "127.0.0.1") || strstr(address, "localhost") || 
        strstr(address, "0.0.0.0") || strstr(address, "::1")) {
        return create_result(0, THREAT_NETWORK, NULL);
    }
    
    // Block privileged ports
    if (port < 1024) {
        return create_result(0, THREAT_NETWORK, NULL);
    }
    
    // All network operations blocked in sandbox
    return create_result(0, THREAT_NETWORK, NULL);
}

security_result_t* check_memory_operation(void* address, int size, int flags) {
    // Block executable memory allocation
    if (flags & 0x40) { // PAGE_EXECUTE_READWRITE
        return create_result(0, THREAT_MEMORY_EXEC, NULL);
    }
    
    // Block large allocations
    if (size > 10 * 1024 * 1024) { // 10MB limit
        return create_result(0, THREAT_MEMORY_EXEC, NULL);
    }
    
    return create_result(1, THREAT_NONE, "malloc");
}

int is_malicious_pattern(const char* data, size_t length) {
    if (!data || length == 0) return 0;
    
    for (int i = 0; i < 13; i++) {
        if (strstr(data, malicious_patterns[i])) {
            return 1;
        }
    }
    
    // Check for shellcode patterns
    if (length > 10) {
        unsigned char* bytes = (unsigned char*)data;
        int suspicious_bytes = 0;
        
        for (size_t i = 0; i < length - 1; i++) {
            // Common shellcode patterns
            if ((bytes[i] == 0x90 && bytes[i+1] == 0x90) || // NOP sled
                (bytes[i] == 0xCC) || // INT3
                (bytes[i] == 0xEB && bytes[i+1] < 0x10)) { // Short jumps
                suspicious_bytes++;
            }
        }
        
        if (suspicious_bytes > length / 10) return 1;
    }
    
    return 0;
}

void free_security_result(security_result_t* result) {
    if (result) {
        free(result->ios_equivalent);
        free(result);
    }
}