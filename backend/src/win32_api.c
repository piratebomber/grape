#include "../include/sandbox.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Extended Windows API emulation
static char virtual_filesystem[1024][256];
static int file_count = 0;

// Kernel32.dll functions
int win32_CreateFileA(const char* filename, int access, int share, void* security, int creation, int flags, void* template) {
    printf("[WIN32] CreateFile: %s\n", filename ? filename : "NULL");
    
    // Simulate file handle
    if (file_count < 1024) {
        strncpy(virtual_filesystem[file_count], filename ? filename : "unknown", 255);
        return 100 + file_count++; // Return fake handle
    }
    return -1; // INVALID_HANDLE_VALUE
}

int win32_ReadFile(int handle, void* buffer, int bytes_to_read, int* bytes_read, void* overlapped) {
    printf("[WIN32] ReadFile: handle=%d, bytes=%d\n", handle, bytes_to_read);
    
    if (handle >= 100 && handle < 100 + file_count && buffer && bytes_read) {
        // Simulate reading some data
        const char* sample_data = "Sample file content from virtual filesystem\n";
        int len = strlen(sample_data);
        int to_copy = bytes_to_read < len ? bytes_to_read : len;
        
        memcpy(buffer, sample_data, to_copy);
        *bytes_read = to_copy;
        return 1; // TRUE
    }
    
    if (bytes_read) *bytes_read = 0;
    return 0; // FALSE
}

int win32_WriteFile(int handle, const void* buffer, int bytes_to_write, int* bytes_written, void* overlapped) {
    printf("[WIN32] WriteFile: handle=%d, bytes=%d\n", handle, bytes_to_write);
    
    if (buffer && bytes_to_write > 0) {
        printf("[WIN32] File content: %.*s", bytes_to_write, (const char*)buffer);
        if (bytes_written) *bytes_written = bytes_to_write;
        return 1; // TRUE
    }
    
    if (bytes_written) *bytes_written = 0;
    return 0; // FALSE
}

int win32_CloseHandle(int handle) {
    printf("[WIN32] CloseHandle: %d\n", handle);
    return 1; // TRUE
}

// User32.dll functions
int win32_MessageBoxW(void* hwnd, const wchar_t* text, const wchar_t* caption, int type) {
    printf("[WIN32] MessageBoxW called (type: %d)\n", type);
    return 1; // IDOK
}

void* win32_GetDC(void* hwnd) {
    printf("[WIN32] GetDC called\n");
    return (void*)0x12345678; // Fake DC handle
}

int win32_ReleaseDC(void* hwnd, void* hdc) {
    printf("[WIN32] ReleaseDC called\n");
    return 1;
}

// GDI32.dll functions
void* win32_CreateSolidBrush(int color) {
    printf("[WIN32] CreateSolidBrush: color=0x%08X\n", color);
    return (void*)0x87654321; // Fake brush handle
}

int win32_DeleteObject(void* object) {
    printf("[WIN32] DeleteObject called\n");
    return 1;
}

int win32_TextOutA(void* hdc, int x, int y, const char* string, int length) {
    printf("[WIN32] TextOut: (%d,%d) '%.*s'\n", x, y, length, string ? string : "");
    return 1;
}

// Registry functions
int win32_RegOpenKeyExA(void* hkey, const char* subkey, int options, int access, void** result) {
    printf("[WIN32] RegOpenKeyEx: %s\n", subkey ? subkey : "NULL");
    if (result) *result = (void*)0xABCDEF00; // Fake registry key
    return 0; // ERROR_SUCCESS
}

int win32_RegQueryValueExA(void* hkey, const char* value_name, void* reserved, int* type, void* data, int* data_size) {
    printf("[WIN32] RegQueryValueEx: %s\n", value_name ? value_name : "NULL");
    
    if (data && data_size && *data_size > 0) {
        const char* fake_value = "FakeRegistryValue";
        int len = strlen(fake_value) + 1;
        if (*data_size >= len) {
            strcpy((char*)data, fake_value);
            if (type) *type = 1; // REG_SZ
            *data_size = len;
            return 0; // ERROR_SUCCESS
        }
    }
    
    return 2; // ERROR_FILE_NOT_FOUND
}

int win32_RegCloseKey(void* hkey) {
    printf("[WIN32] RegCloseKey called\n");
    return 0; // ERROR_SUCCESS
}

// Process and thread functions
int win32_GetCurrentProcessId(void) {
    printf("[WIN32] GetCurrentProcessId\n");
    return 1234; // Fake PID
}

int win32_GetCurrentThreadId(void) {
    printf("[WIN32] GetCurrentThreadId\n");
    return 5678; // Fake TID
}

void win32_Sleep(int milliseconds) {
    printf("[WIN32] Sleep: %d ms\n", milliseconds);
    // In real implementation, would use platform sleep
}

// Memory functions
void* win32_VirtualAlloc(void* address, int size, int allocation_type, int protect) {
    printf("[WIN32] VirtualAlloc: size=%d\n", size);
    return malloc(size); // Simple malloc for simulation
}

int win32_VirtualFree(void* address, int size, int free_type) {
    printf("[WIN32] VirtualFree called\n");
    free(address);
    return 1; // TRUE
}