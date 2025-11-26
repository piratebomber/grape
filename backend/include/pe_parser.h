#ifndef PE_PARSER_H
#define PE_PARSER_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint16_t machine;
    uint16_t sections;
    uint32_t timestamp;
    uint32_t symbol_table;
    uint32_t symbol_count;
    uint16_t optional_size;
    uint16_t characteristics;
} pe_header_t;

typedef struct {
    char name[8];
    uint32_t virtual_size;
    uint32_t virtual_address;
    uint32_t raw_size;
    uint32_t raw_offset;
    uint32_t characteristics;
} pe_section_t;

typedef struct {
    pe_header_t header;
    pe_section_t* sections;
    uint8_t* data;
    size_t size;
    uint32_t entry_point;
} pe_binary_t;

pe_binary_t* parse_pe(const char* filename);
void free_pe(pe_binary_t* pe);
int validate_pe(pe_binary_t* pe);

#endif