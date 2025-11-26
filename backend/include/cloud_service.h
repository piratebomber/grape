#ifndef CLOUD_SERVICE_H
#define CLOUD_SERVICE_H

#include <stdint.h>
#include "translator.h"
#include "sandbox.h"

typedef struct {
    char* session_id;
    char* server_url;
    int connected;
    int offload_enabled;
} cloud_session_t;

typedef struct {
    int success;
    char* translated_code;
    char* error_message;
    size_t execution_time_ms;
} cloud_result_t;

// Cloud session management
cloud_session_t* create_cloud_session(const char* server_url);
void destroy_cloud_session(cloud_session_t* session);
int connect_to_cloud(cloud_session_t* session);
int disconnect_from_cloud(cloud_session_t* session);

// Cloud translation
cloud_result_t* cloud_translate_pe(cloud_session_t* session, const uint8_t* pe_data, size_t pe_size);
cloud_result_t* cloud_execute_program(cloud_session_t* session, const char* translated_code, vm_state_t* vm_state);
void free_cloud_result(cloud_result_t* result);

// State synchronization
int upload_vm_state(cloud_session_t* session, vm_state_t* vm);
vm_state_t* download_vm_state(cloud_session_t* session);
int sync_console_output(cloud_session_t* session, console_t* console);

#endif