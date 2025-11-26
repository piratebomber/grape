#ifndef CONTEXT_MANAGER_H
#define CONTEXT_MANAGER_H

#include <stdint.h>

typedef struct {
    uint32_t eax, ebx, ecx, edx;
    uint32_t esi, edi, esp, ebp;
    uint32_t eip, eflags;
    uint16_t cs, ds, es, fs, gs, ss;
    uint32_t cr0, cr2, cr3, cr4;
    uint32_t dr0, dr1, dr2, dr3, dr6, dr7;
} cpu_context_t;

typedef struct {
    uint32_t context_id;
    uint32_t vm_id;
    cpu_context_t cpu_state;
    uint8_t fpu_state[512];
    int valid;
} context_entry_t;

typedef struct {
    context_entry_t* contexts;
    size_t count;
    size_t capacity;
    uint32_t next_context_id;
} cmm_t;

cmm_t* cmm_create(void);
void cmm_destroy(cmm_t* cmm);
uint32_t cmm_save_context(cmm_t* cmm, uint32_t vm_id, cpu_context_t* context);
int cmm_restore_context(cmm_t* cmm, uint32_t context_id, cpu_context_t* context);
int cmm_delete_context(cmm_t* cmm, uint32_t context_id);
context_entry_t* cmm_get_context(cmm_t* cmm, uint32_t context_id);
int cmm_switch_context(cmm_t* cmm, uint32_t from_id, uint32_t to_id);

#endif