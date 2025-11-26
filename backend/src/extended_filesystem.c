#include "../include/extended_win32_api.h"
#include "../include/security_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern security_result_t* intelligent_check_file_operation(const char* path, int access_flags);

int CopyFileA(const char* existing, const char* new_file, int fail_if_exists) {
    security_result_t* result1 = intelligent_check_file_operation(existing, 0x80000000);
    security_result_t* result2 = intelligent_check_file_operation(new_file, 0x40000000);
    
    if (!result1->allowed || !result2->allowed) {
        printf("[SECURITY] File copy blocked\n");
        free_security_result(result1);
        free_security_result(result2);
        return 0;
    }
    
    printf("[FILE] Copy: %s -> %s\n", existing, new_file);
    int success = ios_copy_file(result1->ios_equivalent, result2->ios_equivalent);
    
    free_security_result(result1);
    free_security_result(result2);
    return success;
}

int MoveFileA(const char* existing, const char* new_file) {
    security_result_t* result1 = intelligent_check_file_operation(existing, 0x80000000);
    security_result_t* result2 = intelligent_check_file_operation(new_file, 0x40000000);
    
    if (!result1->allowed || !result2->allowed) {
        printf("[SECURITY] File move blocked\n");
        free_security_result(result1);
        free_security_result(result2);
        return 0;
    }
    
    printf("[FILE] Move: %s -> %s\n", existing, new_file);
    int success = ios_move_file(result1->ios_equivalent, result2->ios_equivalent);
    
    free_security_result(result1);
    free_security_result(result2);
    return success;
}

int DeleteFileA(const char* filename) {
    security_result_t* result = intelligent_check_file_operation(filename, 0x10000);
    
    if (!result->allowed) {
        printf("[SECURITY] File delete blocked\n");
        free_security_result(result);
        return 0;
    }
    
    printf("[FILE] Delete: %s\n", filename);
    int success = ios_delete_file(result->ios_equivalent);
    
    free_security_result(result);
    return success;
}

int CreateDirectoryA(const char* path, void* security) {
    security_result_t* result = intelligent_check_file_operation(path, 0x40000000);
    
    if (!result->allowed) {
        printf("[SECURITY] Directory create blocked\n");
        free_security_result(result);
        return 0;
    }
    
    printf("[FILE] CreateDir: %s\n", path);
    int success = ios_create_directory(result->ios_equivalent);
    
    free_security_result(result);
    return success;
}

void* FindFirstFileA(const char* filename, void* find_data) {
    security_result_t* result = intelligent_check_file_operation(filename, 0x80000000);
    
    if (!result->allowed) {
        printf("[SECURITY] File enumeration blocked\n");
        free_security_result(result);
        return (void*)-1;
    }
    
    printf("[FILE] FindFirst: %s\n", filename);
    void* handle = ios_find_first_file(result->ios_equivalent, find_data);
    
    free_security_result(result);
    return handle;
}

int GetFileAttributesA(const char* filename) {
    security_result_t* result = intelligent_check_file_operation(filename, 0x80000000);
    
    if (!result->allowed) {
        printf("[SECURITY] File attributes blocked\n");
        free_security_result(result);
        return -1;
    }
    
    printf("[FILE] GetAttributes: %s\n", filename);
    int attrs = ios_get_file_attributes(result->ios_equivalent);
    
    free_security_result(result);
    return attrs;
}

// iOS filesystem bridge functions
extern int ios_copy_file(const char* src, const char* dst);
extern int ios_move_file(const char* src, const char* dst);
extern int ios_delete_file(const char* path);
extern int ios_create_directory(const char* path);
extern void* ios_find_first_file(const char* pattern, void* find_data);
extern int ios_get_file_attributes(const char* path);