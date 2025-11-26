#include "context_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

cmm_t* cmm_create(void) {
    cmm_t* cmm = malloc(sizeof(cmm_t));
    if (!cmm) return NULL;
    
    cmm->contexts = malloc(sizeof(context_entry_t) * 64);
    cmm->count = 0;
    cmm->capacity = 64;
    cmm->next_context_id = 1;
    
    printf("[CMM] Context Management Module initialized\n");
    return cmm;
}

void cmm_destroy(cmm_t* cmm) {
    if (!cmm) return;
    
    free(cmm->contexts);
    free(cmm);
    
    printf("[CMM] Context Management Module destroyed\n");
}

uint32_t cmm_save_context(cmm_t* cmm, uint32_t vm_id, cpu_context_t* context) {
    if (!cmm || !context || cmm->count >= cmm->capacity) return 0;
    
    context_entry_t* entry = &cmm->contexts[cmm->count];
    entry->context_id = cmm->next_context_id++;
    entry->vm_id = vm_id;
    entry->cpu_state = *context;
    entry->valid = 1;
    
    // Clear FPU state
    memset(entry->fpu_state, 0, sizeof(entry->fpu_state));
    
    cmm->count++;
    
    printf("[CMM] Saved context %u for VM %u\n", entry->context_id, vm_id);
    return entry->context_id;
}

int cmm_restore_context(cmm_t* cmm, uint32_t context_id, cpu_context_t* context) {
    if (!cmm || !context) return 0;
    
    for (size_t i = 0; i < cmm->count; i++) {
        if (cmm->contexts[i].context_id == context_id && cmm->contexts[i].valid) {
            *context = cmm->contexts[i].cpu_state;
            printf("[CMM] Restored context %u\n", context_id);
            return 1;
        }
    }
    return 0;
}

int cmm_delete_context(cmm_t* cmm, uint32_t context_id) {
    if (!cmm) return 0;
    
    for (size_t i = 0; i < cmm->count; i++) {
        if (cmm->contexts[i].context_id == context_id) {
            cmm->contexts[i].valid = 0;
            printf("[CMM] Deleted context %u\n", context_id);
            return 1;
        }
    }
    return 0;
}

context_entry_t* cmm_get_context(cmm_t* cmm, uint32_t context_id) {
    if (!cmm) return NULL;
    
    for (size_t i = 0; i < cmm->count; i++) {
        if (cmm->contexts[i].context_id == context_id && cmm->contexts[i].valid) {
            return &cmm->contexts[i];
        }
    }
    return NULL;
}

int cmm_switch_context(cmm_t* cmm, uint32_t from_id, uint32_t to_id) {
    context_entry_t* from_ctx = cmm_get_context(cmm, from_id);
    context_entry_t* to_ctx = cmm_get_context(cmm, to_id);
    
    if (!from_ctx || !to_ctx) return 0;
    
    // Context switch would happen here in real implementation
    printf("[CMM] Context switch from %u to %u\n", from_id, to_id);
    return 1;
}