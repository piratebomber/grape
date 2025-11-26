#ifndef SNAPSHOT_SYSTEM_H
#define SNAPSHOT_SYSTEM_H

#include <stdint.h>
#include <time.h>
#include "sandbox.h"
#include "translator.h"

typedef struct {
    char snapshot_id[64];
    time_t timestamp;
    uint32_t registers[16];
    uint8_t* memory_data;
    size_t memory_size;
    uint32_t stack_pointer;
    uint32_t instruction_pointer;
    char* console_output;
    size_t console_size;
    instruction_t* program_state;
    size_t instruction_count;
    size_t current_instruction;
} snapshot_t;

typedef struct {
    snapshot_t** snapshots;
    size_t count;
    size_t capacity;
    char* base_path;
} snapshot_manager_t;

// Snapshot management
snapshot_manager_t* create_snapshot_manager(const char* base_path);
void destroy_snapshot_manager(snapshot_manager_t* manager);

// Snapshot operations
snapshot_t* create_snapshot(vm_state_t* vm, console_t* console, c_program_t* program, size_t current_inst);
int save_snapshot(snapshot_manager_t* manager, snapshot_t* snapshot);
snapshot_t* load_snapshot(snapshot_manager_t* manager, const char* snapshot_id);
void free_snapshot(snapshot_t* snapshot);

// State restoration
int restore_vm_from_snapshot(vm_state_t* vm, snapshot_t* snapshot);
int restore_console_from_snapshot(console_t* console, snapshot_t* snapshot);
int restore_program_from_snapshot(c_program_t* program, snapshot_t* snapshot);

// Replay functionality
typedef struct {
    snapshot_t* base_snapshot;
    instruction_t* replay_instructions;
    size_t instruction_count;
    size_t current_position;
    int is_replaying;
} replay_session_t;

replay_session_t* create_replay_session(snapshot_t* base_snapshot);
void destroy_replay_session(replay_session_t* session);
int replay_step(replay_session_t* session, vm_state_t* vm, console_t* console);
int replay_to_position(replay_session_t* session, size_t position, vm_state_t* vm, console_t* console);

#endif