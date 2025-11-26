#include "../include/snapshot_system.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

snapshot_manager_t* create_snapshot_manager(const char* base_path) {
    snapshot_manager_t* manager = malloc(sizeof(snapshot_manager_t));
    if (!manager) return NULL;
    
    manager->snapshots = malloc(sizeof(snapshot_t*) * 64);
    manager->count = 0;
    manager->capacity = 64;
    manager->base_path = strdup(base_path);
    
    printf("[SNAPSHOT] Manager created at: %s\n", base_path);
    return manager;
}

void destroy_snapshot_manager(snapshot_manager_t* manager) {
    if (manager) {
        for (size_t i = 0; i < manager->count; i++) {
            free_snapshot(manager->snapshots[i]);
        }
        free(manager->snapshots);
        free(manager->base_path);
        free(manager);
    }
}

snapshot_t* create_snapshot(vm_state_t* vm, console_t* console, c_program_t* program, size_t current_inst) {
    if (!vm) return NULL;
    
    snapshot_t* snapshot = malloc(sizeof(snapshot_t));
    if (!snapshot) return NULL;
    
    // Generate unique ID
    snprintf(snapshot->snapshot_id, sizeof(snapshot->snapshot_id), 
             "snap_%ld_%d", time(NULL), rand() % 10000);
    
    snapshot->timestamp = time(NULL);
    
    // Copy registers
    memcpy(snapshot->registers, vm->registers, sizeof(vm->registers));
    
    // Copy memory
    snapshot->memory_size = vm->memory_size;
    snapshot->memory_data = malloc(vm->memory_size);
    memcpy(snapshot->memory_data, vm->memory, vm->memory_size);
    
    // Copy VM state
    snapshot->stack_pointer = vm->stack_pointer;
    snapshot->instruction_pointer = vm->instruction_pointer;
    
    // Copy console output
    if (console && console->output_buffer) {
        snapshot->console_size = console->output_size;
        snapshot->console_output = malloc(console->output_size + 1);
        memcpy(snapshot->console_output, console->output_buffer, console->output_size);
        snapshot->console_output[console->output_size] = '\0';
    } else {
        snapshot->console_output = NULL;
        snapshot->console_size = 0;
    }
    
    // Copy program state
    if (program) {
        snapshot->instruction_count = program->count;
        snapshot->program_state = malloc(sizeof(instruction_t) * program->count);
        memcpy(snapshot->program_state, program->instructions, 
               sizeof(instruction_t) * program->count);
        snapshot->current_instruction = current_inst;
    } else {
        snapshot->program_state = NULL;
        snapshot->instruction_count = 0;
        snapshot->current_instruction = 0;
    }
    
    printf("[SNAPSHOT] Created: %s at instruction %zu\n", 
           snapshot->snapshot_id, current_inst);
    
    return snapshot;
}

int save_snapshot(snapshot_manager_t* manager, snapshot_t* snapshot) {
    if (!manager || !snapshot) return 0;
    
    if (manager->count >= manager->capacity) {
        manager->capacity *= 2;
        manager->snapshots = realloc(manager->snapshots, 
                                   sizeof(snapshot_t*) * manager->capacity);
    }
    
    manager->snapshots[manager->count++] = snapshot;
    
    // Save to file
    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/%s.snap", 
             manager->base_path, snapshot->snapshot_id);
    
    FILE* file = fopen(filepath, "wb");
    if (!file) return 0;
    
    // Write snapshot header
    fwrite(snapshot, sizeof(snapshot_t), 1, file);
    
    // Write memory data
    fwrite(snapshot->memory_data, snapshot->memory_size, 1, file);
    
    // Write console output
    if (snapshot->console_output) {
        fwrite(snapshot->console_output, snapshot->console_size, 1, file);
    }
    
    // Write program state
    if (snapshot->program_state) {
        fwrite(snapshot->program_state, sizeof(instruction_t), 
               snapshot->instruction_count, file);
    }
    
    fclose(file);
    
    printf("[SNAPSHOT] Saved: %s (%zu bytes)\n", 
           snapshot->snapshot_id, snapshot->memory_size);
    
    return 1;
}

snapshot_t* load_snapshot(snapshot_manager_t* manager, const char* snapshot_id) {
    if (!manager || !snapshot_id) return NULL;
    
    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/%s.snap", 
             manager->base_path, snapshot_id);
    
    FILE* file = fopen(filepath, "rb");
    if (!file) return NULL;
    
    snapshot_t* snapshot = malloc(sizeof(snapshot_t));
    
    // Read snapshot header
    fread(snapshot, sizeof(snapshot_t), 1, file);
    
    // Read memory data
    snapshot->memory_data = malloc(snapshot->memory_size);
    fread(snapshot->memory_data, snapshot->memory_size, 1, file);
    
    // Read console output
    if (snapshot->console_size > 0) {
        snapshot->console_output = malloc(snapshot->console_size + 1);
        fread(snapshot->console_output, snapshot->console_size, 1, file);
        snapshot->console_output[snapshot->console_size] = '\0';
    }
    
    // Read program state
    if (snapshot->instruction_count > 0) {
        snapshot->program_state = malloc(sizeof(instruction_t) * snapshot->instruction_count);
        fread(snapshot->program_state, sizeof(instruction_t), 
              snapshot->instruction_count, file);
    }
    
    fclose(file);
    
    printf("[SNAPSHOT] Loaded: %s\n", snapshot_id);
    return snapshot;
}

int restore_vm_from_snapshot(vm_state_t* vm, snapshot_t* snapshot) {
    if (!vm || !snapshot) return 0;
    
    // Restore registers
    memcpy(vm->registers, snapshot->registers, sizeof(vm->registers));
    
    // Restore memory
    if (vm->memory_size != snapshot->memory_size) {
        free(vm->memory);
        vm->memory = malloc(snapshot->memory_size);
        vm->memory_size = snapshot->memory_size;
    }
    memcpy(vm->memory, snapshot->memory_data, snapshot->memory_size);
    
    // Restore VM state
    vm->stack_pointer = snapshot->stack_pointer;
    vm->instruction_pointer = snapshot->instruction_pointer;
    vm->running = 1;
    
    printf("[SNAPSHOT] VM restored from: %s\n", snapshot->snapshot_id);
    return 1;
}

int restore_console_from_snapshot(console_t* console, snapshot_t* snapshot) {
    if (!console || !snapshot) return 0;
    
    if (snapshot->console_output) {
        if (console->output_capacity < snapshot->console_size + 1) {
            console->output_capacity = snapshot->console_size + 1;
            console->output_buffer = realloc(console->output_buffer, 
                                           console->output_capacity);
        }
        
        memcpy(console->output_buffer, snapshot->console_output, 
               snapshot->console_size);
        console->output_buffer[snapshot->console_size] = '\0';
        console->output_size = snapshot->console_size;
    }
    
    return 1;
}

replay_session_t* create_replay_session(snapshot_t* base_snapshot) {
    if (!base_snapshot) return NULL;
    
    replay_session_t* session = malloc(sizeof(replay_session_t));
    session->base_snapshot = base_snapshot;
    session->replay_instructions = base_snapshot->program_state;
    session->instruction_count = base_snapshot->instruction_count;
    session->current_position = 0;
    session->is_replaying = 0;
    
    printf("[REPLAY] Session created from: %s\n", base_snapshot->snapshot_id);
    return session;
}

void destroy_replay_session(replay_session_t* session) {
    if (session) {
        free(session);
    }
}

int replay_step(replay_session_t* session, vm_state_t* vm, console_t* console) {
    if (!session || !vm || session->current_position >= session->instruction_count) {
        return 0;
    }
    
    instruction_t* inst = &session->replay_instructions[session->current_position];
    
    // Execute instruction
    int result = execute_instruction(vm, inst, console);
    
    session->current_position++;
    
    printf("[REPLAY] Step %zu/%zu: OP=%d\n", 
           session->current_position, session->instruction_count, inst->op);
    
    return result;
}

int replay_to_position(replay_session_t* session, size_t position, vm_state_t* vm, console_t* console) {
    if (!session || !vm) return 0;
    
    // Restore base state
    restore_vm_from_snapshot(vm, session->base_snapshot);
    restore_console_from_snapshot(console, session->base_snapshot);
    
    session->current_position = 0;
    
    // Replay to target position
    while (session->current_position < position && 
           session->current_position < session->instruction_count) {
        if (!replay_step(session, vm, console)) break;
    }
    
    printf("[REPLAY] Replayed to position %zu\n", position);
    return 1;
}

void free_snapshot(snapshot_t* snapshot) {
    if (snapshot) {
        free(snapshot->memory_data);
        free(snapshot->console_output);
        free(snapshot->program_state);
        free(snapshot);
    }
}