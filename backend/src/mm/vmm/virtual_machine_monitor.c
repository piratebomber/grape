#include "virtual_machine_monitor.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

vmm_t* vmm_create(void) {
    vmm_t* vmm = malloc(sizeof(vmm_t));
    if (!vmm) return NULL;
    
    vmm->vms = malloc(sizeof(vm_context_t*) * 16);
    vmm->count = 0;
    vmm->capacity = 16;
    vmm->next_vm_id = 1;
    
    printf("[VMM] Virtual Machine Monitor initialized\n");
    return vmm;
}

void vmm_destroy(vmm_t* vmm) {
    if (!vmm) return;
    
    for (size_t i = 0; i < vmm->count; i++) {
        if (vmm->vms[i]) {
            free(vmm->vms[i]->registers);
            free(vmm->vms[i]->memory);
            free(vmm->vms[i]);
        }
    }
    free(vmm->vms);
    free(vmm);
    
    printf("[VMM] Virtual Machine Monitor destroyed\n");
}

uint32_t vmm_create_vm(vmm_t* vmm, size_t memory_size) {
    if (!vmm || vmm->count >= vmm->capacity) return 0;
    
    vm_context_t* vm = malloc(sizeof(vm_context_t));
    if (!vm) return 0;
    
    vm->vm_id = vmm->next_vm_id++;
    vm->state = 0; // STOPPED
    vm->registers = calloc(16, sizeof(uint32_t));
    vm->memory = calloc(memory_size, 1);
    vm->memory_size = memory_size;
    vm->cr0 = 0x60000010; // Default CR0
    vm->cr3 = 0; // Page directory base
    vm->cr4 = 0; // Default CR4
    vm->running = 0;
    
    vmm->vms[vmm->count++] = vm;
    
    printf("[VMM] Created VM %u with %zu bytes memory\n", vm->vm_id, memory_size);
    return vm->vm_id;
}

int vmm_destroy_vm(vmm_t* vmm, uint32_t vm_id) {
    if (!vmm) return 0;
    
    for (size_t i = 0; i < vmm->count; i++) {
        if (vmm->vms[i] && vmm->vms[i]->vm_id == vm_id) {
            free(vmm->vms[i]->registers);
            free(vmm->vms[i]->memory);
            free(vmm->vms[i]);
            
            // Shift remaining VMs
            for (size_t j = i; j < vmm->count - 1; j++) {
                vmm->vms[j] = vmm->vms[j + 1];
            }
            vmm->count--;
            
            printf("[VMM] Destroyed VM %u\n", vm_id);
            return 1;
        }
    }
    return 0;
}

vm_context_t* vmm_get_vm(vmm_t* vmm, uint32_t vm_id) {
    if (!vmm) return NULL;
    
    for (size_t i = 0; i < vmm->count; i++) {
        if (vmm->vms[i] && vmm->vms[i]->vm_id == vm_id) {
            return vmm->vms[i];
        }
    }
    return NULL;
}

int vmm_switch_vm(vmm_t* vmm, uint32_t from_id, uint32_t to_id) {
    vm_context_t* from_vm = vmm_get_vm(vmm, from_id);
    vm_context_t* to_vm = vmm_get_vm(vmm, to_id);
    
    if (!from_vm || !to_vm) return 0;
    
    // Save current VM state
    from_vm->running = 0;
    from_vm->state = 1; // SUSPENDED
    
    // Switch to new VM
    to_vm->running = 1;
    to_vm->state = 2; // RUNNING
    
    printf("[VMM] Switched from VM %u to VM %u\n", from_id, to_id);
    return 1;
}

int vmm_save_state(vmm_t* vmm, uint32_t vm_id) {
    vm_context_t* vm = vmm_get_vm(vmm, vm_id);
    if (!vm) return 0;
    
    // State is already in memory, just mark as saved
    printf("[VMM] Saved state for VM %u\n", vm_id);
    return 1;
}

int vmm_restore_state(vmm_t* vmm, uint32_t vm_id) {
    vm_context_t* vm = vmm_get_vm(vmm, vm_id);
    if (!vm) return 0;
    
    // Restore from saved state
    vm->running = 1;
    vm->state = 2; // RUNNING
    
    printf("[VMM] Restored state for VM %u\n", vm_id);
    return 1;
}