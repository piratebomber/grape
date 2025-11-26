#ifndef GRAPE_BRIDGE_H
#define GRAPE_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char* output;
    int success;
    char* error_message;
} grape_result_t;

// Main API functions for Swift integration
grape_result_t* grape_load_exe(const char* file_path);
grape_result_t* grape_execute_program(const char* translated_code);
grape_result_t* grape_get_console_output(void);
void grape_cleanup_result(grape_result_t* result);
void grape_stop_execution(void);
int grape_is_running(void);

#ifdef __cplusplus
}
#endif

#endif