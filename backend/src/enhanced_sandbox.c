#include "../include/sandbox.h"
#include "../include/security_monitor.h"
#include "../include/translator.h"
#include <stdlib.h>
#include <string.h>

extern int is_program_terminated(void);
extern void reset_security_state(void);

typedef struct {
    uint32_t eax, ebx, ecx, edx, esi, edi, esp, ebp, eip;
    uint32_t flags;
} cpu_state_t;

static cpu_state_t cpu_state = {0};

int enhanced_execute_instruction(vm_state_t* vm, instruction_t* inst, console_t* console) {
    if (is_program_terminated()) {
        vm->running = 0;
        vm_write_console(console, "[SECURITY] Program terminated by security monitor\n");
        return 0;
    }
    
    switch (inst->op) {
        case OP_MOV:
            cpu_state.eax = (inst->arg1 == 0) ? inst->arg2 : cpu_state.eax;
            cpu_state.ebx = (inst->arg1 == 1) ? inst->arg2 : cpu_state.ebx;
            cpu_state.ecx = (inst->arg1 == 2) ? inst->arg2 : cpu_state.ecx;
            cpu_state.edx = (inst->arg1 == 3) ? inst->arg2 : cpu_state.edx;
            break;
            
        case OP_ADD:
            if (inst->arg1 < 4 && inst->arg2 < 4) {
                uint32_t* regs[] = {&cpu_state.eax, &cpu_state.ebx, &cpu_state.ecx, &cpu_state.edx};
                *regs[inst->result & 3] = *regs[inst->arg1] + *regs[inst->arg2];
            }
            break;
            
        case OP_INT:
            if (inst->arg1 == 0x21) { // DOS interrupt
                handle_dos_interrupt(vm, console);
            } else if (inst->arg1 == 0x80) { // System call
                handle_system_call(vm, console);
            }
            break;
            
        case OP_CALL:
            handle_api_call(vm, inst->arg1, console);
            break;
            
        case OP_RET:
            vm->running = 0;
            return 0;
            
        default:
            break;
    }
    
    vm->instruction_pointer++;
    return 1;
}

void handle_dos_interrupt(vm_state_t* vm, console_t* console) {
    switch (cpu_state.eax & 0xFF) {
        case 0x09: // Print string
            vm_write_console(console, "DOS: Print string function called\n");
            break;
        case 0x4C: // Exit program
            vm_write_console(console, "DOS: Program exit\n");
            vm->running = 0;
            break;
        default:
            vm_write_console(console, "DOS: Unknown function\n");
            break;
    }
}

void handle_system_call(vm_state_t* vm, console_t* console) {
    vm_write_console(console, "[SECURITY] System call blocked\n");
    vm->running = 0;
}

void handle_api_call(vm_state_t* vm, uint32_t address, console_t* console) {
    // Simulate API call based on address
    switch (address % 10) {
        case 0: // File operation
            vm_write_console(console, "[API] File operation intercepted\n");
            ios_write_to_documents("sandbox_file.txt", "API call data", 13);
            break;
            
        case 1: // Registry operation
            vm_write_console(console, "[API] Registry operation intercepted\n");
            ios_store_user_preference("sandbox_key", "API value");
            break;
            
        case 2: // Message box
            vm_write_console(console, "[API] MessageBox intercepted\n");
            ios_show_alert("Sandbox Alert", "Windows program message");
            break;
            
        case 3: // Memory allocation
            vm_write_console(console, "[API] Memory allocation intercepted\n");
            break;
            
        default:
            vm_write_console(console, "[API] Unknown API call\n");
            break;
    }
}

vm_state_t* create_enhanced_vm(size_t memory_size) {
    vm_state_t* vm = create_vm(memory_size);
    if (vm) {
        reset_security_state();
        memset(&cpu_state, 0, sizeof(cpu_state_t));
        cpu_state.esp = memory_size - 1000;
    }
    return vm;
}