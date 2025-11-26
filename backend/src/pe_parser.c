#include "../include/pe_parser.h"
#include <stdlib.h>
#include <string.h>

pe_binary_t* parse_pe(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) return NULL;
    
    pe_binary_t* pe = malloc(sizeof(pe_binary_t));
    if (!pe) {
        fclose(file);
        return NULL;
    }
    
    // Get file size
    fseek(file, 0, SEEK_END);
    pe->size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // Read entire file
    pe->data = malloc(pe->size);
    fread(pe->data, 1, pe->size, file);
    fclose(file);
    
    // Check DOS header
    if (pe->size < 64 || pe->data[0] != 'M' || pe->data[1] != 'Z') {
        free_pe(pe);
        return NULL;
    }
    
    // Get PE header offset
    uint32_t pe_offset = *(uint32_t*)(pe->data + 60);
    if (pe_offset + sizeof(pe_header_t) > pe->size) {
        free_pe(pe);
        return NULL;
    }
    
    // Parse PE header
    uint8_t* pe_header_data = pe->data + pe_offset + 4; // Skip PE signature
    memcpy(&pe->header, pe_header_data, sizeof(pe_header_t));
    
    // Parse sections
    pe->sections = malloc(pe->header.sections * sizeof(pe_section_t));
    uint8_t* section_data = pe_header_data + sizeof(pe_header_t) + pe->header.optional_size;
    
    for (int i = 0; i < pe->header.sections; i++) {
        memcpy(&pe->sections[i], section_data + i * 40, sizeof(pe_section_t));
    }
    
    // Get entry point from optional header
    if (pe->header.optional_size >= 16) {
        pe->entry_point = *(uint32_t*)(pe_header_data + sizeof(pe_header_t) + 16);
    } else {
        pe->entry_point = 0;
    }
    
    return pe;
}

void free_pe(pe_binary_t* pe) {
    if (pe) {
        free(pe->data);
        free(pe->sections);
        free(pe);
    }
}

int validate_pe(pe_binary_t* pe) {
    if (!pe || !pe->data || pe->size < 64) return 0;
    if (pe->header.sections == 0 || pe->header.sections > 100) return 0;
    return 1;
}