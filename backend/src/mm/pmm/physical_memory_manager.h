#ifndef PHYSICAL_MEMORY_MANAGER_H
#define PHYSICAL_MEMORY_MANAGER_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t base_address;
    uint32_t size;
    int allocated;
    uint32_t vm_id;
} memory_block_t;

typedef struct {
    memory_block_t* blocks;
    size_t block_count;
    size_t total_memory;
    size_t free_memory;
    uint8_t* memory_pool;
    uint32_t* page_table;
    size_t page_count;
} pmm_t;

pmm_t* pmm_create(size_t total_memory);
void pmm_destroy(pmm_t* pmm);
uint32_t pmm_allocate(pmm_t* pmm, size_t size, uint32_t vm_id);
int pmm_free(pmm_t* pmm, uint32_t address);
int pmm_map_page(pmm_t* pmm, uint32_t virtual_addr, uint32_t physical_addr);
int pmm_unmap_page(pmm_t* pmm, uint32_t virtual_addr);
uint32_t pmm_get_physical_addr(pmm_t* pmm, uint32_t virtual_addr);
size_t pmm_get_free_memory(pmm_t* pmm);
int pmm_defragment(pmm_t* pmm);

#endif