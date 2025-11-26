#include "execution_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void* execution_thread_func(void* arg);

emm_t* emm_create(vmm_t* vmm, cmm_t* cmm, tmm_t* tmm) {
    emm_t* emm = malloc(sizeof(emm_t));
    if (!emm) return NULL;
    
    emm->contexts = malloc(sizeof(execution_context_t) * 32);
    emm->count = 0;
    emm->capacity = 32;
    emm->next_execution_id = 1;
    emm->vmm = vmm;
    emm->cmm = cmm;
    emm->tmm = tmm;
    
    printf("[EMM] Execution Management Module initialized\n");
    return emm;
}

void emm_destroy(emm_t* emm) {
    if (!emm) return;
    
    // Terminate all executions
    for (size_t i = 0; i < emm->count; i++) {
        if (emm->contexts[i].state != EXEC_TERMINATED) {
            emm_terminate_execution(emm, emm->contexts[i].execution_id);
        }
    }
    
    free(emm->contexts);
    free(emm);
    
    printf("[EMM] Execution Management Module destroyed\n");
}

uint32_t emm_start_execution(emm_t* emm, uint32_t vm_id, c_program_t* program) {
    if (!emm || !program || emm->count >= emm->capacity) return 0;
    
    execution_context_t* ctx = &emm->contexts[emm->count];
    ctx->execution_id = emm->next_execution_id++;
    ctx->vm_id = vm_id;
    ctx->state = EXEC_RUNNING;
    ctx->program = program;
    ctx->current_instruction = 0;
    ctx->breakpoint_count = 0;
    ctx->step_mode = 0;
    
    // Create execution thread
    ctx->execution_thread_id = tmm_create_thread(emm->tmm, vm_id, execution_thread_func, ctx);
    
    if (ctx->execution_thread_id == 0) {
        return 0;
    }
    
    emm->count++;
    
    printf("[EMM] Started execution %u for VM %u\n", ctx->execution_id, vm_id);
    return ctx->execution_id;
}

int emm_pause_execution(emm_t* emm, uint32_t execution_id) {
    execution_context_t* ctx = emm_get_context(emm, execution_id);
    if (!ctx || ctx->state != EXEC_RUNNING) return 0;
    
    ctx->state = EXEC_PAUSED;
    tmm_suspend_thread(emm->tmm, ctx->execution_thread_id);
    
    printf("[EMM] Paused execution %u\n", execution_id);
    return 1;
}

int emm_resume_execution(emm_t* emm, uint32_t execution_id) {
    execution_context_t* ctx = emm_get_context(emm, execution_id);
    if (!ctx || ctx->state != EXEC_PAUSED) return 0;
    
    ctx->state = EXEC_RUNNING;
    tmm_resume_thread(emm->tmm, ctx->execution_thread_id);
    
    printf("[EMM] Resumed execution %u\n", execution_id);
    return 1;
}

int emm_step_execution(emm_t* emm, uint32_t execution_id) {
    execution_context_t* ctx = emm_get_context(emm, execution_id);
    if (!ctx) return 0;
    
    ctx->step_mode = 1;
    
    if (ctx->state == EXEC_PAUSED) {
        ctx->state = EXEC_STEPPING;
        tmm_resume_thread(emm->tmm, ctx->execution_thread_id);
    }
    
    printf("[EMM] Step execution %u\n", execution_id);
    return 1;
}

int emm_terminate_execution(emm_t* emm, uint32_t execution_id) {
    execution_context_t* ctx = emm_get_context(emm, execution_id);
    if (!ctx || ctx->state == EXEC_TERMINATED) return 0;
    
    ctx->state = EXEC_TERMINATED;
    tmm_terminate_thread(emm->tmm, ctx->execution_thread_id);
    
    printf("[EMM] Terminated execution %u\n", execution_id);
    return 1;
}

int emm_set_breakpoint(emm_t* emm, uint32_t execution_id, uint32_t address) {
    execution_context_t* ctx = emm_get_context(emm, execution_id);
    if (!ctx || ctx->breakpoint_count >= 64) return 0;
    
    ctx->breakpoints[ctx->breakpoint_count++] = address;
    
    printf("[EMM] Set breakpoint at 0x%08X for execution %u\n", address, execution_id);
    return 1;
}

int emm_remove_breakpoint(emm_t* emm, uint32_t execution_id, uint32_t address) {
    execution_context_t* ctx = emm_get_context(emm, execution_id);
    if (!ctx) return 0;
    
    for (size_t i = 0; i < ctx->breakpoint_count; i++) {
        if (ctx->breakpoints[i] == address) {
            // Shift remaining breakpoints
            for (size_t j = i; j < ctx->breakpoint_count - 1; j++) {
                ctx->breakpoints[j] = ctx->breakpoints[j + 1];
            }
            ctx->breakpoint_count--;
            
            printf("[EMM] Removed breakpoint at 0x%08X for execution %u\n", address, execution_id);
            return 1;
        }
    }
    
    return 0;
}

execution_context_t* emm_get_context(emm_t* emm, uint32_t execution_id) {
    if (!emm) return NULL;
    
    for (size_t i = 0; i < emm->count; i++) {
        if (emm->contexts[i].execution_id == execution_id) {
            return &emm->contexts[i];
        }
    }
    return NULL;
}

static void* execution_thread_func(void* arg) {
    execution_context_t* ctx = (execution_context_t*)arg;
    if (!ctx || !ctx->program) return NULL;
    
    printf("[EMM] Execution thread started for execution %u\n", ctx->execution_id);
    
    while (ctx->state != EXEC_TERMINATED && ctx->current_instruction < ctx->program->count) {
        if (ctx->state == EXEC_PAUSED) {
            // Wait for resume
            continue;
        }
        
        instruction_t* inst = &ctx->program->instructions[ctx->current_instruction];
        uint32_t current_addr = ctx->current_instruction * 4; // Assume 4-byte instructions
        
        // Check breakpoints
        for (size_t i = 0; i < ctx->breakpoint_count; i++) {
            if (ctx->breakpoints[i] == current_addr) {
                printf("[EMM] Breakpoint hit at 0x%08X\n", current_addr);
                ctx->state = EXEC_PAUSED;
                break;
            }
        }
        
        if (ctx->state == EXEC_PAUSED) continue;
        
        // Execute instruction (simplified)
        printf("[EMM] Executing instruction %zu: OP=%d\n", ctx->current_instruction, inst->op);
        
        ctx->current_instruction++;
        
        // Handle step mode
        if (ctx->step_mode) {
            ctx->state = EXEC_PAUSED;
            ctx->step_mode = 0;
        }
        
        // Small delay to prevent tight loop
        usleep(1000); // 1ms
    }
    
    ctx->state = EXEC_TERMINATED;
    printf("[EMM] Execution thread completed for execution %u\n", ctx->execution_id);
    
    return NULL;
}