#ifndef SYSTEM_MANAGEMENT_H
#define SYSTEM_MANAGEMENT_H

#include <stdint.h>

typedef struct {
    uint32_t smm_base;
    uint32_t smm_size;
    uint8_t* smm_memory;
    int smm_active;
    uint32_t saved_state[16];
} smm_context_t;

typedef struct {
    smm_context_t* contexts;
    size_t count;
    int global_smm_enabled;
    uint32_t smm_revision;
} smm_t;

smm_t* smm_create(void);
void smm_destroy(smm_t* smm);
int smm_enter(smm_t* smm, uint32_t vm_id);
int smm_exit(smm_t* smm, uint32_t vm_id);
int smm_handle_interrupt(smm_t* smm, uint32_t interrupt_vector);
int smm_power_management(smm_t* smm, uint32_t power_state);
int smm_thermal_management(smm_t* smm, uint32_t temperature);

#endif