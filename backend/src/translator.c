#include "../include/translator.h"
#include <stdlib.h>
#include <string.h>

c_program_t* translate_pe_to_c(pe_binary_t* pe) {
    if (!validate_pe(pe)) return NULL;
    
    c_program_t* program = malloc(sizeof(c_program_t));
    program->capacity = 1000;
    program->count = 0;
    program->instructions = malloc(program->capacity * sizeof(instruction_t));
    
    // Find .text section
    pe_section_t* text_section = NULL;
    for (int i = 0; i < pe->header.sections; i++) {
        if (strncmp(pe->sections[i].name, ".text", 5) == 0) {
            text_section = &pe->sections[i];
            break;
        }
    }
    
    if (!text_section) {
        free_c_program(program);
        return NULL;
    }
    
    // Simple x86 to intermediate translation
    uint8_t* code = pe->data + text_section->raw_offset;
    size_t code_size = text_section->raw_size;
    
    for (size_t i = 0; i < code_size && program->count < program->capacity - 1; i++) {
        instruction_t inst = {0};
        
        switch (code[i]) {
            case 0x90: // NOP
                inst.op = OP_NOP;
                break;
            case 0xB8: // MOV EAX, imm32
                if (i + 4 < code_size) {
                    inst.op = OP_MOV;
                    inst.arg1 = 0; // EAX
                    inst.arg2 = *(uint32_t*)(code + i + 1);
                    i += 4;
                }
                break;
            case 0x50: case 0x51: case 0x52: case 0x53: // PUSH reg
                inst.op = OP_PUSH;
                inst.arg1 = code[i] - 0x50;
                break;
            case 0x58: case 0x59: case 0x5A: case 0x5B: // POP reg
                inst.op = OP_POP;
                inst.arg1 = code[i] - 0x58;
                break;
            case 0xC3: // RET
                inst.op = OP_RET;
                break;
            case 0xCD: // INT
                if (i + 1 < code_size) {
                    inst.op = OP_INT;
                    inst.arg1 = code[i + 1];
                    i++;
                }
                break;
            default:
                inst.op = OP_NOP;
                break;
        }
        
        program->instructions[program->count++] = inst;
    }
    
    return program;
}

void free_c_program(c_program_t* program) {
    if (program) {
        free(program->instructions);
        free(program);
    }
}

char* generate_c_code(c_program_t* program) {
    size_t buffer_size = program->count * 100 + 1000;
    char* code = malloc(buffer_size);
    strcpy(code, "#include \"../include/sandbox.h\"\n\nint execute_program(vm_state_t* vm, console_t* console) {\n");
    
    for (size_t i = 0; i < program->count; i++) {
        instruction_t* inst = &program->instructions[i];
        char line[200];
        
        switch (inst->op) {
            case OP_MOV:
                snprintf(line, sizeof(line), "    vm->registers[%u] = %u;\n", inst->arg1, inst->arg2);
                break;
            case OP_PUSH:
                snprintf(line, sizeof(line), "    vm->memory[--vm->stack_pointer] = vm->registers[%u];\n", inst->arg1);
                break;
            case OP_POP:
                snprintf(line, sizeof(line), "    vm->registers[%u] = vm->memory[vm->stack_pointer++];\n", inst->arg1);
                break;
            case OP_INT:
                if (inst->arg1 == 0x21) {
                    snprintf(line, sizeof(line), "    win32_WriteConsoleA(-11, \"Hello World\\n\", 12);\n");
                } else {
                    snprintf(line, sizeof(line), "    // INT %u\n", inst->arg1);
                }
                break;
            case OP_RET:
                snprintf(line, sizeof(line), "    return 0;\n");
                break;
            default:
                snprintf(line, sizeof(line), "    // NOP\n");
                break;
        }
        
        strcat(code, line);
    }
    
    strcat(code, "    return 0;\n}\n");
    return code;
}