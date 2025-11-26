#ifndef SANDBOX_H
#define SANDBOX_H

#include <stdint.h>

typedef struct {
    uint32_t registers[16];
    uint8_t* memory;
    size_t memory_size;
    uint32_t stack_pointer;
    uint32_t instruction_pointer;
    int running;
} vm_state_t;

typedef struct {
    char* output_buffer;
    size_t output_size;
    size_t output_capacity;
} console_t;

vm_state_t* create_vm(size_t memory_size);
void destroy_vm(vm_state_t* vm);
int execute_instruction(vm_state_t* vm, instruction_t* inst, console_t* console);
void vm_write_console(console_t* console, const char* text);
char* get_console_output(console_t* console);

// Windows API emulation
int win32_MessageBoxA(const char* text, const char* caption, int type);
int win32_GetStdHandle(int handle_id);
int win32_WriteConsoleA(int handle, const char* buffer, int length);

#endif