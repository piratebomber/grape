#include "../include/security_monitor.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static const char* critical_files[] = {
    "kernel32.dll", "ntdll.dll", "user32.dll", "advapi32.dll",
    "shell32.dll", "ole32.dll", "oleaut32.dll", "msvcrt.dll"
};

static const char* suspicious_registry[] = {
    "Run", "RunOnce", "RunServices", "RunServicesOnce",
    "Winlogon", "Explorer", "Shell", "Userinit"
};

static const char* malware_signatures[] = {
    "\x4D\x5A\x90\x00", // PE header
    "\xEB\xFE", // Infinite loop
    "\xCC\xCC\xCC\xCC", // INT3 padding
    "\x90\x90\x90\x90" // NOP sled
};

int detect_pe_injection(const uint8_t* data, size_t size) {
    if (size < 64) return 0;
    
    // Check for PE header
    if (data[0] == 'M' && data[1] == 'Z') {
        uint32_t pe_offset = *(uint32_t*)(data + 60);
        if (pe_offset < size - 4 && 
            data[pe_offset] == 'P' && data[pe_offset + 1] == 'E') {
            return 1; // Potential PE injection
        }
    }
    return 0;
}

int detect_shellcode_pattern(const uint8_t* data, size_t size) {
    int suspicious_count = 0;
    
    for (size_t i = 0; i < size - 4; i++) {
        // Check for malware signatures
        for (int j = 0; j < 4; j++) {
            if (memcmp(data + i, malware_signatures[j], 4) == 0) {
                suspicious_count++;
                break;
            }
        }
        
        // Check for excessive NOPs
        if (data[i] == 0x90) {
            int nop_count = 0;
            for (size_t k = i; k < size && data[k] == 0x90; k++) {
                nop_count++;
            }
            if (nop_count > 10) suspicious_count += 2;
        }
        
        // Check for suspicious jump patterns
        if (data[i] == 0xEB && i + 1 < size) {
            int8_t offset = (int8_t)data[i + 1];
            if (offset < 0 && abs(offset) < 20) {
                suspicious_count++; // Potential infinite loop
            }
        }
    }
    
    return suspicious_count > 3;
}

int detect_api_hooking(const char* api_name) {
    if (!api_name) return 0;
    
    const char* dangerous_apis[] = {
        "SetWindowsHookEx", "CreateRemoteThread", "WriteProcessMemory",
        "VirtualAllocEx", "OpenProcess", "TerminateProcess",
        "RegSetValueEx", "RegCreateKeyEx", "CreateFile",
        "LoadLibrary", "GetProcAddress", "VirtualProtect"
    };
    
    for (int i = 0; i < 12; i++) {
        if (strstr(api_name, dangerous_apis[i])) {
            return 1;
        }
    }
    
    return 0;
}

int detect_registry_persistence(const char* key_path) {
    if (!key_path) return 0;
    
    for (int i = 0; i < 8; i++) {
        if (strstr(key_path, suspicious_registry[i])) {
            return 1;
        }
    }
    
    return 0;
}

int detect_file_system_abuse(const char* file_path) {
    if (!file_path) return 0;
    
    // Check for system file access
    for (int i = 0; i < 8; i++) {
        if (strstr(file_path, critical_files[i])) {
            return 1;
        }
    }
    
    // Check for suspicious paths
    if (strstr(file_path, "\\Temp\\") || 
        strstr(file_path, "\\AppData\\") ||
        strstr(file_path, "\\System32\\") ||
        strstr(file_path, "\\SysWOW64\\")) {
        return 1;
    }
    
    return 0;
}

threat_level_t assess_threat_level(int detection_count, const char* operation) {
    if (detection_count >= 3) return THREAT_SYSTEM_MODIFY;
    if (detection_count >= 2) return THREAT_PROCESS_INJECT;
    if (detection_count >= 1) {
        if (strstr(operation, "file")) return THREAT_FILE_ACCESS;
        if (strstr(operation, "registry")) return THREAT_REGISTRY_MODIFY;
        if (strstr(operation, "network")) return THREAT_NETWORK;
        return THREAT_MEMORY_EXEC;
    }
    return THREAT_NONE;
}