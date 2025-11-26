#include "grape_bridge.h"
#include "../../backend/include/pe_parser.h"
#include "../../backend/include/translator.h"
#include "../../backend/include/sandbox.h"
#include <stdlib.h>
#include <string.h>

static vm_state_t* global_vm = NULL;
static console_t global_console = {0};
static int is_initialized = 0;

grape_result_t* create_result(const char* output, int success, const char* error) {
    grape_result_t* result = malloc(sizeof(grape_result_t));
    result->success = success;
    result->output = output ? strdup(output) : NULL;
    result->error_message = error ? strdup(error) : NULL;
    return result;
}

grape_result_t* grape_load_exe(const char* file_path) {
    if (!file_path) {
        return create_result(NULL, 0, "Invalid file path");
    }
    
    pe_binary_t* pe = parse_pe(file_path);
    if (!pe) {
        return create_result(NULL, 0, "Failed to parse PE file");
    }
    
    c_program_t* program = translate_pe_to_c(pe);
    if (!program) {
        free_pe(pe);
        return create_result(NULL, 0, "Failed to translate PE file");
    }
    
    char* c_code = generate_c_code(program);
    
    // Initialize VM if not already done
    if (!is_initialized) {
        global_vm = create_vm(1024 * 1024);
        global_console.output_capacity = 8192;
        global_console.output_buffer = calloc(global_console.output_capacity, 1);
        global_console.output_size = 0;
        is_initialized = 1;
    }
    
    grape_result_t* result = create_result(c_code, 1, NULL);
    
    free(c_code);
    free_c_program(program);
    free_pe(pe);
    
    return result;
}

grape_result_t* grape_execute_program(const char* translated_code) {
    if (!is_initialized || !global_vm) {
        return create_result(NULL, 0, "VM not initialized");
    }
    
    // Reset VM state
    memset(global_vm->registers, 0, sizeof(global_vm->registers));
    global_vm->stack_pointer = global_vm->memory_size - 1000;
    global_vm->instruction_pointer = 0;
    global_vm->running = 1;
    
    // Clear console
    global_console.output_size = 0;
    if (global_console.output_buffer) {
        global_console.output_buffer[0] = '\0';
    }
    
    // Simulate execution (in real implementation, would compile and run translated_code)
    vm_write_console(&global_console, "Program executed successfully\n");
    
    return create_result("Execution completed", 1, NULL);
}

grape_result_t* grape_get_console_output(void) {
    if (!is_initialized) {
        return create_result("", 1, NULL);
    }
    
    char* output = get_console_output(&global_console);
    return create_result(output ? output : "", 1, NULL);
}

void grape_cleanup_result(grape_result_t* result) {
    if (result) {
        free(result->output);
        free(result->error_message);
        free(result);
    }
}

void grape_stop_execution(void) {
    if (global_vm) {
        global_vm->running = 0;
    }
}

int grape_is_running(void) {
    return global_vm ? global_vm->running : 0;
}