#include "../include/security_monitor.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    int file_reads;
    int file_writes;
    int registry_reads;
    int registry_writes;
    int process_creates;
    int network_connects;
    char last_files[10][256];
    int file_count;
} behavior_profile_t;

static behavior_profile_t behavior = {0};

int is_suspicious_file_pattern(const char* path, int access_type) {
    if (!path) return 0;
    
    // Suspicious patterns
    const char* suspicious[] = {
        "\\system32\\drivers\\", "\\boot\\", "\\recovery\\",
        "\\program files\\internet explorer\\", "\\windows\\system32\\config\\",
        ".exe.tmp", ".scr", ".pif", ".com", ".bat", ".cmd"
    };
    
    // Check for rapid file enumeration (malware scanning)
    if (behavior.file_count > 50 && access_type == 0) return 1;
    
    // Check for system file modification attempts
    for (int i = 0; i < 6; i++) {
        if (strstr(path, suspicious[i]) && access_type == 1) return 1;
    }
    
    // Check for executable dropping
    for (int i = 6; i < 12; i++) {
        if (strstr(path, suspicious[i]) && access_type == 1) return 1;
    }
    
    // Track file access pattern
    if (behavior.file_count < 10) {
        strncpy(behavior.last_files[behavior.file_count], path, 255);
        behavior.file_count++;
    }
    
    return 0;
}

int is_suspicious_registry_pattern(const char* key, int write_access) {
    if (!key) return 0;
    
    // Persistence mechanisms
    const char* persistence[] = {
        "Run", "RunOnce", "RunServices", "Winlogon\\Shell",
        "Explorer\\Run", "CurrentVersion\\Windows\\Load"
    };
    
    // Service installation
    const char* services[] = {
        "Services\\", "ControlSet\\Services\\", "Enum\\Root\\"
    };
    
    if (write_access) {
        // Check persistence attempts
        for (int i = 0; i < 6; i++) {
            if (strstr(key, persistence[i])) return 1;
        }
        
        // Check service installation
        for (int i = 0; i < 3; i++) {
            if (strstr(key, services[i])) return 1;
        }
        
        // Rapid registry writes (potential data exfiltration)
        behavior.registry_writes++;
        if (behavior.registry_writes > 20) return 1;
    }
    
    return 0;
}

int is_suspicious_network_pattern(const char* address, int port) {
    if (!address) return 0;
    
    // Known malicious patterns
    if (strstr(address, "127.0.0.1") && port != 80 && port != 443) return 1;
    if (port == 4444 || port == 1337 || port == 31337) return 1; // Common backdoor ports
    
    // Rapid connection attempts
    behavior.network_connects++;
    if (behavior.network_connects > 10) return 1;
    
    return 0;
}

int is_suspicious_process_pattern(const char* process_name, const char* cmd_line) {
    if (!process_name) return 0;
    
    // System process impersonation
    const char* system_procs[] = {
        "svchost.exe", "lsass.exe", "winlogon.exe", "csrss.exe"
    };
    
    for (int i = 0; i < 4; i++) {
        if (strstr(process_name, system_procs[i])) return 1;
    }
    
    // Suspicious command lines
    if (cmd_line) {
        if (strstr(cmd_line, "powershell") && strstr(cmd_line, "-enc")) return 1;
        if (strstr(cmd_line, "cmd.exe /c") && strstr(cmd_line, "&")) return 1;
    }
    
    return 0;
}

security_result_t* intelligent_check_file_operation(const char* path, int access_flags) {
    if (!path) return create_result(0, THREAT_FILE_ACCESS, NULL);
    
    int suspicious = is_suspicious_file_pattern(path, access_flags & 0x40000000 ? 1 : 0);
    
    if (suspicious) {
        return create_result(0, THREAT_FILE_ACCESS, NULL);
    }
    
    // Allow with iOS translation
    char* ios_path = malloc(512);
    snprintf(ios_path, 512, "/var/mobile/Containers/Data/Application/Documents/%s", 
             strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path);
    
    return create_result(1, THREAT_NONE, ios_path);
}

security_result_t* intelligent_check_registry_operation(const char* key, int write_access) {
    if (!key) return create_result(0, THREAT_REGISTRY_MODIFY, NULL);
    
    int suspicious = is_suspicious_registry_pattern(key, write_access);
    
    if (suspicious) {
        return create_result(0, THREAT_REGISTRY_MODIFY, NULL);
    }
    
    // Allow with NSUserDefaults translation
    return create_result(1, THREAT_NONE, "NSUserDefaults");
}

security_result_t* intelligent_check_network_operation(const char* address, int port) {
    if (!address) return create_result(0, THREAT_NETWORK, NULL);
    
    int suspicious = is_suspicious_network_pattern(address, port);
    
    if (suspicious) {
        return create_result(0, THREAT_NETWORK, NULL);
    }
    
    // Allow sandboxed network
    return create_result(1, THREAT_NONE, "sandboxed_network");
}

void reset_behavior_profile(void) {
    memset(&behavior, 0, sizeof(behavior_profile_t));
}