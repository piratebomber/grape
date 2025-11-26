#ifndef ENHANCED_SANDBOX_H
#define ENHANCED_SANDBOX_H

#include "sandbox.h"
#include "translator.h"

int enhanced_execute_instruction(vm_state_t* vm, instruction_t* inst, console_t* console);
void handle_dos_interrupt(vm_state_t* vm, console_t* console);
void handle_system_call(vm_state_t* vm, console_t* console);
void handle_api_call(vm_state_t* vm, uint32_t address, console_t* console);
vm_state_t* create_enhanced_vm(size_t memory_size);

// iOS bridge functions
extern void ios_write_to_documents(const char* filename, const void* data, int size);
extern void ios_store_user_preference(const char* key, const char* value);
extern void ios_show_alert(const char* title, const char* message);

#endif