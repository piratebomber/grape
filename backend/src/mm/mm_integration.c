#include "mm_integration.h"
#include <stdlib.h>
#include <stdio.h>

mm_system_t* mm_system_create(size_t total_memory) {
    mm_system_t* system = malloc(sizeof(mm_system_t));
    if (!system) return NULL;
    
    // Initialize all memory management modules
    system->pmm = pmm_create(total_memory);
    system->vmm = vmm_create();
    system->cmm = cmm_create();
    system->smm = smm_create();
    system->tmm = tmm_create();
    system->emm = emm_create(system->vmm, system->cmm, system->tmm);
    
    if (!system->pmm || !system->vmm || !system->cmm || 
        !system->smm || !system->tmm || !system->emm) {
        mm_system_destroy(system);
        return NULL;
    }
    
    system->initialized = 1;
    
    printf("[MM] Memory Management System initialized with %zu bytes\n", total_memory);
    return system;
}

void mm_system_destroy(mm_system_t* system) {
    if (!system) return;
    
    if (system->emm) emm_destroy(system->emm);
    if (system->tmm) tmm_destroy(system->tmm);
    if (system->smm) smm_destroy(system->smm);
    if (system->cmm) cmm_destroy(system->cmm);
    if (system->vmm) vmm_destroy(system->vmm);
    if (system->pmm) pmm_destroy(system->pmm);
    
    free(system);
    
    printf("[MM] Memory Management System destroyed\n");
}

uint32_t mm_create_vm_with_memory(mm_system_t* system, size_t vm_memory) {
    if (!system || !system->initialized) return 0;
    
    // Allocate physical memory for VM
    uint32_t memory_base = pmm_allocate(system->pmm, vm_memory, 0);
    if (memory_base == 0) {
        printf("[MM] Failed to allocate %zu bytes for VM\n", vm_memory);
        return 0;
    }
    
    // Create VM
    uint32_t vm_id = vmm_create_vm(system->vmm, vm_memory);
    if (vm_id == 0) {
        pmm_free(system->pmm, memory_base);
        return 0;
    }
    
    // Map VM memory
    vm_context_t* vm = vmm_get_vm(system->vmm, vm_id);
    if (vm) {
        // Set up memory mapping
        for (size_t i = 0; i < vm_memory; i += 4096) {
            pmm_map_page(system->pmm, i, memory_base + i);
        }
    }
    
    printf("[MM] Created VM %u with %zu bytes memory at 0x%08X\n", vm_id, vm_memory, memory_base);
    return vm_id;
}

int mm_execute_program(mm_system_t* system, uint32_t vm_id, c_program_t* program) {
    if (!system || !system->initialized || !program) return 0;
    
    // Verify VM exists
    vm_context_t* vm = vmm_get_vm(system->vmm, vm_id);
    if (!vm) return 0;
    
    // Start execution
    uint32_t execution_id = emm_start_execution(system->emm, vm_id, program);
    if (execution_id == 0) return 0;
    
    // Enter SMM for system management
    smm_enter(system->smm, vm_id);
    
    printf("[MM] Started program execution for VM %u (execution %u)\n", vm_id, execution_id);
    return execution_id;
}

int mm_pause_vm(mm_system_t* system, uint32_t vm_id) {
    if (!system || !system->initialized) return 0;
    
    // Find execution context for this VM
    for (size_t i = 0; i < system->emm->count; i++) {
        if (system->emm->contexts[i].vm_id == vm_id) {
            uint32_t execution_id = system->emm->contexts[i].execution_id;
            return emm_pause_execution(system->emm, execution_id);
        }
    }
    
    return 0;
}

int mm_resume_vm(mm_system_t* system, uint32_t vm_id) {
    if (!system || !system->initialized) return 0;
    
    // Find execution context for this VM
    for (size_t i = 0; i < system->emm->count; i++) {
        if (system->emm->contexts[i].vm_id == vm_id) {
            uint32_t execution_id = system->emm->contexts[i].execution_id;
            return emm_resume_execution(system->emm, execution_id);
        }
    }
    
    return 0;
}

int mm_terminate_vm(mm_system_t* system, uint32_t vm_id) {
    if (!system || !system->initialized) return 0;
    
    // Terminate execution
    for (size_t i = 0; i < system->emm->count; i++) {
        if (system->emm->contexts[i].vm_id == vm_id) {
            uint32_t execution_id = system->emm->contexts[i].execution_id;
            emm_terminate_execution(system->emm, execution_id);
            break;
        }
    }
    
    // Exit SMM
    smm_exit(system->smm, vm_id);
    
    // Free VM memory
    vm_context_t* vm = vmm_get_vm(system->vmm, vm_id);
    if (vm) {
        // Unmap pages
        for (size_t i = 0; i < vm->memory_size; i += 4096) {
            pmm_unmap_page(system->pmm, i);
        }
    }
    
    // Destroy VM
    vmm_destroy_vm(system->vmm, vm_id);
    
    printf("[MM] Terminated VM %u\n", vm_id);
    return 1;
}