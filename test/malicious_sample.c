#include <stdio.h>
#include <windows.h>

// Sample program that will trigger security blocks
int main() {
    printf("Testing security monitoring...\n");
    
    // This will be blocked - system file access
    HANDLE file = CreateFileA("C:\\Windows\\System32\\kernel32.dll", 
                             GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    
    // This will be blocked - registry modification
    HKEY key;
    RegOpenKeyExA(HKEY_LOCAL_MACHINE, 
                  "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run",
                  0, KEY_WRITE, &key);
    
    // This will be blocked - process creation
    STARTUPINFOA si = {0};
    PROCESS_INFORMATION pi = {0};
    CreateProcessA("cmd.exe", NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
    
    // This will be allowed and translated
    MessageBoxA(NULL, "Hello from sandbox!", "Test", MB_OK);
    
    printf("Program completed.\n");
    return 0;
}