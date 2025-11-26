#include "../include/translator.h"
#include <stdlib.h>
#include <string.h>

// Enhanced translator with more x86 instruction support
static void add_instruction(c_program_t* program, opcode_t op, uint32_t arg1, uint32_t arg2, uint32_t result) {
    if (program->count >= program->capacity - 1) {
        program->capacity *= 2;
        program->instructions = realloc(program->instructions, program->capacity * sizeof(instruction_t));
    }
    
    instruction_t inst = {op, arg1, arg2, result};
    program->instructions[program->count++] = inst;
}

static int decode_modrm(uint8_t modrm, uint32_t* reg, uint32_t* rm) {
    *reg = (modrm >> 3) & 7;
    *rm = modrm & 7;
    return (modrm >> 6) & 3; // mod field
}

c_program_t* advanced_translate_pe(pe_binary_t* pe) {
    if (!validate_pe(pe)) return NULL;
    
    c_program_t* program = malloc(sizeof(c_program_t));
    program->capacity = 2000;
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
    
    uint8_t* code = pe->data + text_section->raw_offset;
    size_t code_size = text_section->raw_size;
    
    for (size_t i = 0; i < code_size && program->count < program->capacity - 10; i++) {
        uint8_t opcode = code[i];
        
        switch (opcode) {
            case 0x90: // NOP
                add_instruction(program, OP_NOP, 0, 0, 0);
                break;
                
            case 0x50: case 0x51: case 0x52: case 0x53: // PUSH reg
            case 0x54: case 0x55: case 0x56: case 0x57:
                add_instruction(program, OP_PUSH, opcode - 0x50, 0, 0);
                break;
                
            case 0x58: case 0x59: case 0x5A: case 0x5B: // POP reg
            case 0x5C: case 0x5D: case 0x5E: case 0x5F:
                add_instruction(program, OP_POP, opcode - 0x58, 0, 0);
                break;
                
            case 0xB8: case 0xB9: case 0xBA: case 0xBB: // MOV reg, imm32
            case 0xBC: case 0xBD: case 0xBE: case 0xBF:
                if (i + 4 < code_size) {
                    uint32_t imm = *(uint32_t*)(code + i + 1);
                    add_instruction(program, OP_MOV, opcode - 0xB8, imm, 0);
                    i += 4;
                }
                break;
                
            case 0x01: // ADD r/m32, r32
                if (i + 1 < code_size) {
                    uint32_t reg, rm;
                    decode_modrm(code[i + 1], &reg, &rm);
                    add_instruction(program, OP_ADD, rm, reg, rm);
                    i++;
                }
                break;
                
            case 0x29: // SUB r/m32, r32
                if (i + 1 < code_size) {
                    uint32_t reg, rm;
                    decode_modrm(code[i + 1], &reg, &rm);
                    add_instruction(program, OP_SUB, rm, reg, rm);
                    i++;
                }
                break;
                
            case 0x39: // CMP r/m32, r32
                if (i + 1 < code_size) {
                    uint32_t reg, rm;
                    decode_modrm(code[i + 1], &reg, &rm);
                    add_instruction(program, OP_CMP, rm, reg, 0);
                    i++;
                }
                break;
                
            case 0x74: // JE rel8
                if (i + 1 < code_size) {
                    int8_t offset = (int8_t)code[i + 1];
                    add_instruction(program, OP_JE, i + 2 + offset, 0, 0);
                    i++;
                }
                break;
                
            case 0x75: // JNE rel8
                if (i + 1 < code_size) {
                    int8_t offset = (int8_t)code[i + 1];
                    add_instruction(program, OP_JNE, i + 2 + offset, 0, 0);
                    i++;
                }
                break;
                
            case 0xEB: // JMP rel8
                if (i + 1 < code_size) {
                    int8_t offset = (int8_t)code[i + 1];
                    add_instruction(program, OP_JMP, i + 2 + offset, 0, 0);
                    i++;
                }
                break;
                
            case 0xE8: // CALL rel32
                if (i + 4 < code_size) {
                    int32_t offset = *(int32_t*)(code + i + 1);
                    add_instruction(program, OP_CALL, i + 5 + offset, 0, 0);
                    i += 4;
                }
                break;
                
            case 0xC3: // RET
                add_instruction(program, OP_RET, 0, 0, 0);
                break;
                
            case 0xCD: // INT imm8
                if (i + 1 < code_size) {
                    add_instruction(program, OP_INT, code[i + 1], 0, 0);
                    i++;
                }
                break;
                
            default:
                // Unknown instruction - treat as NOP
                add_instruction(program, OP_NOP, 0, 0, 0);
                break;
        }
    }
    
    return program;
}