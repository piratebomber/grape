#include "system_management.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

smm_t* smm_create(void) {
    smm_t* smm = malloc(sizeof(smm_t));
    if (!smm) return NULL;
    
    smm->contexts = malloc(sizeof(smm_context_t) * 8);
    smm->count = 0;
    smm->global_smm_enabled = 1;
    smm->smm_revision = 0x30000;
    
    // Initialize SMM contexts
    for (int i = 0; i < 8; i++) {
        smm->contexts[i].smm_base = 0xA0000 + (i * 0x8000);
        smm->contexts[i].smm_size = 0x8000;
        smm->contexts[i].smm_memory = calloc(0x8000, 1);
        smm->contexts[i].smm_active = 0;
        memset(smm->contexts[i].saved_state, 0, sizeof(smm->contexts[i].saved_state));
    }
    
    printf("[SMM] System Management Mode initialized\n");
    return smm;
}

void smm_destroy(smm_t* smm) {
    if (!smm) return;
    
    for (int i = 0; i < 8; i++) {
        free(smm->contexts[i].smm_memory);
    }
    free(smm->contexts);
    free(smm);
    
    printf("[SMM] System Management Mode destroyed\n");
}

int smm_enter(smm_t* smm, uint32_t vm_id) {
    if (!smm || !smm->global_smm_enabled) return 0;
    
    if (vm_id >= 8) return 0;
    
    smm_context_t* ctx = &smm->contexts[vm_id];
    if (ctx->smm_active) return 0; // Already in SMM
    
    // Save current state
    // In real implementation, would save all CPU state
    ctx->smm_active = 1;
    
    printf("[SMM] Entered SMM for VM %u\n", vm_id);
    return 1;
}

int smm_exit(smm_t* smm, uint32_t vm_id) {
    if (!smm || vm_id >= 8) return 0;
    
    smm_context_t* ctx = &smm->contexts[vm_id];
    if (!ctx->smm_active) return 0; // Not in SMM
    
    // Restore saved state
    ctx->smm_active = 0;
    
    printf("[SMM] Exited SMM for VM %u\n", vm_id);
    return 1;
}

int smm_handle_interrupt(smm_t* smm, uint32_t interrupt_vector) {
    if (!smm) return 0;
    
    switch (interrupt_vector) {
        case 0x02: // NMI
            printf("[SMM] Handling NMI interrupt\n");
            break;
        case 0x08: // Double fault
            printf("[SMM] Handling double fault\n");
            break;
        case 0x12: // Machine check
            printf("[SMM] Handling machine check\n");
            break;
        default:
            printf("[SMM] Handling interrupt vector 0x%02X\n", interrupt_vector);
            break;
    }
    
    return 1;
}

int smm_power_management(smm_t* smm, uint32_t power_state) {
    if (!smm) return 0;
    
    switch (power_state) {
        case 0: // C0 - Active
            printf("[SMM] Power state: Active\n");
            break;
        case 1: // C1 - Halt
            printf("[SMM] Power state: Halt\n");
            break;
        case 2: // C2 - Stop clock
            printf("[SMM] Power state: Stop clock\n");
            break;
        case 3: // C3 - Sleep
            printf("[SMM] Power state: Sleep\n");
            break;
        default:
            printf("[SMM] Unknown power state: %u\n", power_state);
            return 0;
    }
    
    return 1;
}

int smm_thermal_management(smm_t* smm, uint32_t temperature) {
    if (!smm) return 0;
    
    if (temperature > 85) {
        printf("[SMM] THERMAL ALERT: Temperature %u°C - throttling CPU\n", temperature);
        return 2; // Throttle
    } else if (temperature > 70) {
        printf("[SMM] THERMAL WARNING: Temperature %u°C\n", temperature);
        return 1; // Warning
    }
    
    return 0; // Normal
}