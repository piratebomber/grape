#ifndef VIRTUAL_MACHINE_MONITOR_H
#define VIRTUAL_MACHINE_MONITOR_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t vm_id;
    uint32_t state;
    uint32_t* registers;
    uint8_t* memory;
    size_t memory_size;
    uint32_t cr0, cr3, cr4;
    int running;
} vm_context_t;

typedef struct {
    vm_context_t** vms;
    size_t count;
    size_t capacity;
    uint32_t next_vm_id;
} vmm_t;

vmm_t* vmm_create(void);
void vmm_destroy(vmm_t* vmm);
uint32_t vmm_create_vm(vmm_t* vmm, size_t memory_size);
int vmm_destroy_vm(vmm_t* vmm, uint32_t vm_id);
vm_context_t* vmm_get_vm(vmm_t* vmm, uint32_t vm_id);
int vmm_switch_vm(vmm_t* vmm, uint32_t from_id, uint32_t to_id);
int vmm_save_state(vmm_t* vmm, uint32_t vm_id);
int vmm_restore_state(vmm_t* vmm, uint32_t vm_id);

#endif