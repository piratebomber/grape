#include "../include/sandbox.h"
#include "../include/translator.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

vm_state_t* create_vm(size_t memory_size) {
    vm_state_t* vm = malloc(sizeof(vm_state_t));
    if (!vm) return NULL;
    
    memset(vm->registers, 0, sizeof(vm->registers));
    vm->memory = calloc(memory_size, 1);
    vm->memory_size = memory_size;
    vm->stack_pointer = memory_size - 1000; // Stack grows down
    vm->instruction_pointer = 0;
    vm->running = 1;
    
    return vm;
}

void destroy_vm(vm_state_t* vm) {
    if (vm) {
        free(vm->memory);
        free(vm);
    }
}

int execute_instruction(vm_state_t* vm, instruction_t* inst, console_t* console) {
    if (!vm->running) return 0;
    
    switch (inst->op) {
        case OP_MOV:
            vm->registers[inst->arg1 & 15] = inst->arg2;
            break;
        case OP_ADD:
            vm->registers[inst->result & 15] = vm->registers[inst->arg1 & 15] + vm->registers[inst->arg2 & 15];
            break;
        case OP_SUB:
            vm->registers[inst->result & 15] = vm->registers[inst->arg1 & 15] - vm->registers[inst->arg2 & 15];
            break;
        case OP_PUSH:
            if (vm->stack_pointer > 0) {
                vm->memory[--vm->stack_pointer] = vm->registers[inst->arg1 & 15];
            }
            break;
        case OP_POP:
            if (vm->stack_pointer < vm->memory_size - 1) {
                vm->registers[inst->arg1 & 15] = vm->memory[vm->stack_pointer++];
            }
            break;
        case OP_INT:
            if (inst->arg1 == 0x21) {
                vm_write_console(console, "DOS interrupt called\n");
            }
            break;
        case OP_RET:
            vm->running = 0;
            return 0;
        case OP_NOP:
        default:
            break;
    }
    
    vm->instruction_pointer++;
    return 1;
}

void vm_write_console(console_t* console, const char* text) {
    if (!console || !text) return;
    
    size_t len = strlen(text);
    if (console->output_size + len >= console->output_capacity) {
        console->output_capacity = (console->output_size + len) * 2;
        console->output_buffer = realloc(console->output_buffer, console->output_capacity);
    }
    
    strcat(console->output_buffer + console->output_size, text);
    console->output_size += len;
}

char* get_console_output(console_t* console) {
    return console ? console->output_buffer : NULL;
}

// Windows API emulation
int win32_MessageBoxA(const char* text, const char* caption, int type) {
    printf("MessageBox: %s - %s (type: %d)\n", caption ? caption : "", text ? text : "", type);
    return 1; // IDOK
}

int win32_GetStdHandle(int handle_id) {
    return handle_id; // Return handle as-is for simulation
}

int win32_WriteConsoleA(int handle, const char* buffer, int length) {
    if (buffer && length > 0) {
        printf("%.*s", length, buffer);
        fflush(stdout);
    }
    return length;
}