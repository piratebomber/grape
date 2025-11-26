#ifndef MM_INTEGRATION_H
#define MM_INTEGRATION_H

#include "vmm/virtual_machine_monitor.h"
#include "cmm/context_manager.h"
#include "smm/system_management.h"
#include "tmm/thread_manager.h"
#include "pmm/physical_memory_manager.h"
#include "emm/execution_manager.h"

typedef struct {
    vmm_t* vmm;
    cmm_t* cmm;
    smm_t* smm;
    tmm_t* tmm;
    pmm_t* pmm;
    emm_t* emm;
    int initialized;
} mm_system_t;

mm_system_t* mm_system_create(size_t total_memory);
void mm_system_destroy(mm_system_t* system);
uint32_t mm_create_vm_with_memory(mm_system_t* system, size_t vm_memory);
int mm_execute_program(mm_system_t* system, uint32_t vm_id, c_program_t* program);
int mm_pause_vm(mm_system_t* system, uint32_t vm_id);
int mm_resume_vm(mm_system_t* system, uint32_t vm_id);
int mm_terminate_vm(mm_system_t* system, uint32_t vm_id);

#endif