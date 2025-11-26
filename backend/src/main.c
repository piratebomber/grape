#include "../include/pe_parser.h"
#include "../include/translator.h"
#include "../include/sandbox.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("Usage: %s <exe_file>\n", argv[0]);
        return 1;
    }
    
    // Parse PE file
    pe_binary_t* pe = parse_pe(argv[1]);
    if (!pe) {
        printf("Failed to parse PE file: %s\n", argv[1]);
        return 1;
    }
    
    printf("Successfully parsed PE file\n");
    printf("Sections: %d\n", pe->header.sections);
    printf("Entry point: 0x%08X\n", pe->entry_point);
    
    // Translate to intermediate representation
    c_program_t* program = translate_pe_to_c(pe);
    if (!program) {
        printf("Failed to translate PE file\n");
        free_pe(pe);
        return 1;
    }
    
    printf("Translated %zu instructions\n", program->count);
    
    // Generate C code
    char* c_code = generate_c_code(program);
    printf("Generated C code:\n%s\n", c_code);
    
    // Create and run in sandbox
    vm_state_t* vm = create_vm(1024 * 1024); // 1MB memory
    console_t console = {0};
    console.output_capacity = 4096;
    console.output_buffer = calloc(console.output_capacity, 1);
    
    printf("Executing in sandbox...\n");
    for (size_t i = 0; i < program->count && vm->running; i++) {
        execute_instruction(vm, &program->instructions[i], &console);
    }
    
    printf("Console output: %s\n", get_console_output(&console));
    
    // Cleanup
    free(c_code);
    free(console.output_buffer);
    destroy_vm(vm);
    free_c_program(program);
    free_pe(pe);
    
    return 0;
}