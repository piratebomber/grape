#ifndef TRANSLATOR_H
#define TRANSLATOR_H

#include "pe_parser.h"

typedef enum {
    OP_MOV, OP_ADD, OP_SUB, OP_MUL, OP_DIV,
    OP_JMP, OP_JE, OP_JNE, OP_CALL, OP_RET,
    OP_PUSH, OP_POP, OP_CMP, OP_INT, OP_NOP
} opcode_t;

typedef struct {
    opcode_t op;
    uint32_t arg1;
    uint32_t arg2;
    uint32_t result;
} instruction_t;

typedef struct {
    instruction_t* instructions;
    size_t count;
    size_t capacity;
} c_program_t;

c_program_t* translate_pe_to_c(pe_binary_t* pe);
void free_c_program(c_program_t* program);
char* generate_c_code(c_program_t* program);

#endif