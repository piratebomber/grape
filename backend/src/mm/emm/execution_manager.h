#ifndef EXECUTION_MANAGER_H
#define EXECUTION_MANAGER_H

#include <stdint.h>
#include "../vmm/virtual_machine_monitor.h"
#include "../cmm/context_manager.h"
#include "../tmm/thread_manager.h"
#include "../../include/translator.h"

typedef enum {
    EXEC_IDLE,
    EXEC_RUNNING,
    EXEC_PAUSED,
    EXEC_STEPPING,
    EXEC_TERMINATED
} execution_state_t;

typedef struct {
    uint32_t execution_id;
    uint32_t vm_id;
    execution_state_t state;
    c_program_t* program;
    size_t current_instruction;
    uint32_t breakpoints[64];
    size_t breakpoint_count;
    int step_mode;
    uint32_t execution_thread_id;
} execution_context_t;

typedef struct {
    execution_context_t* contexts;
    size_t count;
    size_t capacity;
    uint32_t next_execution_id;
    vmm_t* vmm;
    cmm_t* cmm;
    tmm_t* tmm;
} emm_t;

emm_t* emm_create(vmm_t* vmm, cmm_t* cmm, tmm_t* tmm);
void emm_destroy(emm_t* emm);
uint32_t emm_start_execution(emm_t* emm, uint32_t vm_id, c_program_t* program);
int emm_pause_execution(emm_t* emm, uint32_t execution_id);
int emm_resume_execution(emm_t* emm, uint32_t execution_id);
int emm_step_execution(emm_t* emm, uint32_t execution_id);
int emm_terminate_execution(emm_t* emm, uint32_t execution_id);
int emm_set_breakpoint(emm_t* emm, uint32_t execution_id, uint32_t address);
int emm_remove_breakpoint(emm_t* emm, uint32_t execution_id, uint32_t address);
execution_context_t* emm_get_context(emm_t* emm, uint32_t execution_id);

#endif