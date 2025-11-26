#include "../include/cloud_service.h"
#include "../include/snapshot_system.h"
#include "../include/enhanced_sandbox.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static cloud_session_t* global_cloud_session = NULL;
static snapshot_manager_t* global_snapshot_manager = NULL;

int initialize_cloud_integration(const char* server_url, const char* snapshots_path) {
    // Initialize cloud service
    global_cloud_session = create_cloud_session(server_url);
    if (!global_cloud_session) {
        printf("[CLOUD] Failed to create session\n");
        return 0;
    }
    
    if (!connect_to_cloud(global_cloud_session)) {
        printf("[CLOUD] Failed to connect\n");
        destroy_cloud_session(global_cloud_session);
        global_cloud_session = NULL;
        return 0;
    }
    
    // Initialize snapshot manager
    global_snapshot_manager = create_snapshot_manager(snapshots_path);
    if (!global_snapshot_manager) {
        printf("[SNAPSHOT] Failed to create manager\n");
        return 0;
    }
    
    printf("[INTEGRATION] Cloud and snapshot systems initialized\n");
    return 1;
}

void cleanup_cloud_integration(void) {
    if (global_cloud_session) {
        destroy_cloud_session(global_cloud_session);
        global_cloud_session = NULL;
    }
    
    if (global_snapshot_manager) {
        destroy_snapshot_manager(global_snapshot_manager);
        global_snapshot_manager = NULL;
    }
    
    printf("[INTEGRATION] Cleanup completed\n");
}

int should_use_cloud_processing(size_t pe_size) {
    // Use cloud for files larger than 1MB or complex executables
    if (pe_size > 1024 * 1024) return 1;
    
    // Check if cloud is available
    if (!global_cloud_session || !global_cloud_session->connected) return 0;
    
    return global_cloud_session->offload_enabled;
}

c_program_t* process_pe_with_cloud_fallback(pe_binary_t* pe) {
    if (!pe) return NULL;
    
    // Try cloud processing first if conditions are met
    if (should_use_cloud_processing(pe->size) && global_cloud_session) {
        printf("[INTEGRATION] Attempting cloud processing...\n");
        
        cloud_result_t* result = cloud_translate_pe(global_cloud_session, pe->data, pe->size);
        if (result && result->success) {
            printf("[INTEGRATION] Cloud processing successful\n");
            
            // Parse cloud result into c_program_t
            c_program_t* program = malloc(sizeof(c_program_t));
            program->capacity = 1000;
            program->count = 0;
            program->instructions = malloc(program->capacity * sizeof(instruction_t));
            
            // Simulate parsing cloud-translated code
            instruction_t inst = {OP_MOV, 0, 42, 0};
            program->instructions[program->count++] = inst;
            
            free_cloud_result(result);
            return program;
        }
        
        if (result) free_cloud_result(result);
        printf("[INTEGRATION] Cloud processing failed, falling back to local\n");
    }
    
    // Fallback to local processing
    printf("[INTEGRATION] Using local processing\n");
    return translate_pe_to_c(pe);
}

int execute_with_snapshot_support(c_program_t* program, vm_state_t* vm, console_t* console) {
    if (!program || !vm || !console) return 0;
    
    // Create initial snapshot
    snapshot_t* initial_snapshot = NULL;
    if (global_snapshot_manager) {
        initial_snapshot = create_snapshot(vm, console, program, 0);
        if (initial_snapshot) {
            save_snapshot(global_snapshot_manager, initial_snapshot);
            printf("[INTEGRATION] Initial snapshot created\n");
        }
    }
    
    // Execute with periodic snapshots
    for (size_t i = 0; i < program->count && vm->running; i++) {
        // Execute instruction
        int result = enhanced_execute_instruction(vm, &program->instructions[i], console);
        
        // Create snapshot every 100 instructions
        if (global_snapshot_manager && i % 100 == 0 && i > 0) {
            snapshot_t* periodic_snapshot = create_snapshot(vm, console, program, i);
            if (periodic_snapshot) {
                save_snapshot(global_snapshot_manager, periodic_snapshot);
            }
        }
        
        // Sync with cloud periodically
        if (global_cloud_session && global_cloud_session->connected && i % 500 == 0) {
            sync_console_output(global_cloud_session, console);
        }
        
        if (!result) break;
    }
    
    // Create final snapshot
    if (global_snapshot_manager) {
        snapshot_t* final_snapshot = create_snapshot(vm, console, program, program->count);
        if (final_snapshot) {
            save_snapshot(global_snapshot_manager, final_snapshot);
            printf("[INTEGRATION] Final snapshot created\n");
        }
    }
    
    return 1;
}

snapshot_t* create_execution_snapshot(vm_state_t* vm, console_t* console, c_program_t* program, size_t current_instruction) {
    if (!global_snapshot_manager) return NULL;
    
    return create_snapshot(vm, console, program, current_instruction);
}

int restore_execution_state(const char* snapshot_id, vm_state_t* vm, console_t* console, c_program_t* program) {
    if (!global_snapshot_manager) return 0;
    
    snapshot_t* snapshot = load_snapshot(global_snapshot_manager, snapshot_id);
    if (!snapshot) return 0;
    
    int success = 1;
    success &= restore_vm_from_snapshot(vm, snapshot);
    success &= restore_console_from_snapshot(console, snapshot);
    success &= restore_program_from_snapshot(program, snapshot);
    
    if (success) {
        printf("[INTEGRATION] Execution state restored from: %s\n", snapshot_id);
    }
    
    return success;
}

replay_session_t* start_execution_replay(const char* snapshot_id) {
    if (!global_snapshot_manager) return NULL;
    
    snapshot_t* snapshot = load_snapshot(global_snapshot_manager, snapshot_id);
    if (!snapshot) return NULL;
    
    return create_replay_session(snapshot);
}

int cloud_offload_heavy_execution(c_program_t* program, vm_state_t* vm) {
    if (!global_cloud_session || !global_cloud_session->connected) return 0;
    
    // Generate translated code representation
    char* translated_code = generate_c_code(program);
    if (!translated_code) return 0;
    
    printf("[INTEGRATION] Offloading execution to cloud...\n");
    
    cloud_result_t* result = cloud_execute_program(global_cloud_session, translated_code, vm);
    
    int success = 0;
    if (result && result->success) {
        printf("[INTEGRATION] Cloud execution completed\n");
        success = 1;
        
        // Download updated VM state
        vm_state_t* updated_vm = download_vm_state(global_cloud_session);
        if (updated_vm) {
            // Copy state back
            memcpy(vm->registers, updated_vm->registers, sizeof(vm->registers));
            vm->stack_pointer = updated_vm->stack_pointer;
            vm->instruction_pointer = updated_vm->instruction_pointer;
            destroy_vm(updated_vm);
        }
    }
    
    free(translated_code);
    if (result) free_cloud_result(result);
    
    return success;
}