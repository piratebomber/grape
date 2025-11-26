#include "physical_memory_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define PAGE_SIZE 4096
#define PAGE_PRESENT 0x1
#define PAGE_WRITABLE 0x2

pmm_t* pmm_create(size_t total_memory) {
    pmm_t* pmm = malloc(sizeof(pmm_t));
    if (!pmm) return NULL;
    
    pmm->total_memory = total_memory;
    pmm->free_memory = total_memory;
    pmm->block_count = 0;
    
    // Allocate memory pool
    pmm->memory_pool = malloc(total_memory);
    if (!pmm->memory_pool) {
        free(pmm);
        return NULL;
    }
    
    // Initialize memory blocks (max 1024 blocks)
    pmm->blocks = malloc(sizeof(memory_block_t) * 1024);
    
    // Initialize page table
    pmm->page_count = total_memory / PAGE_SIZE;
    pmm->page_table = calloc(pmm->page_count, sizeof(uint32_t));
    
    printf("[PMM] Physical Memory Manager initialized with %zu bytes\n", total_memory);
    return pmm;
}

void pmm_destroy(pmm_t* pmm) {
    if (!pmm) return;
    
    free(pmm->memory_pool);
    free(pmm->blocks);
    free(pmm->page_table);
    free(pmm);
    
    printf("[PMM] Physical Memory Manager destroyed\n");
}

uint32_t pmm_allocate(pmm_t* pmm, size_t size, uint32_t vm_id) {
    if (!pmm || size == 0 || size > pmm->free_memory) return 0;
    
    // Align size to page boundary
    size = (size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    
    // Find free contiguous block
    uint32_t current_addr = 0;
    size_t current_size = 0;
    
    for (size_t i = 0; i < pmm->page_count; i++) {
        if (!(pmm->page_table[i] & PAGE_PRESENT)) {
            if (current_size == 0) {
                current_addr = i * PAGE_SIZE;
            }
            current_size += PAGE_SIZE;
            
            if (current_size >= size) {
                // Found suitable block
                memory_block_t* block = &pmm->blocks[pmm->block_count++];
                block->base_address = current_addr;
                block->size = size;
                block->allocated = 1;
                block->vm_id = vm_id;
                
                // Mark pages as allocated
                for (size_t j = current_addr / PAGE_SIZE; j < (current_addr + size) / PAGE_SIZE; j++) {
                    pmm->page_table[j] = PAGE_PRESENT | PAGE_WRITABLE;
                }
                
                pmm->free_memory -= size;
                
                printf("[PMM] Allocated %zu bytes at 0x%08X for VM %u\n", size, current_addr, vm_id);
                return current_addr;
            }
        } else {
            current_size = 0;
        }
    }
    
    return 0; // No suitable block found
}

int pmm_free(pmm_t* pmm, uint32_t address) {
    if (!pmm) return 0;
    
    for (size_t i = 0; i < pmm->block_count; i++) {
        if (pmm->blocks[i].base_address == address && pmm->blocks[i].allocated) {
            memory_block_t* block = &pmm->blocks[i];
            
            // Mark pages as free
            for (size_t j = address / PAGE_SIZE; j < (address + block->size) / PAGE_SIZE; j++) {
                pmm->page_table[j] = 0;
            }
            
            pmm->free_memory += block->size;
            block->allocated = 0;
            
            printf("[PMM] Freed %u bytes at 0x%08X\n", block->size, address);
            return 1;
        }
    }
    
    return 0;
}

int pmm_map_page(pmm_t* pmm, uint32_t virtual_addr, uint32_t physical_addr) {
    if (!pmm) return 0;
    
    uint32_t page_index = virtual_addr / PAGE_SIZE;
    if (page_index >= pmm->page_count) return 0;
    
    pmm->page_table[page_index] = (physical_addr & ~(PAGE_SIZE - 1)) | PAGE_PRESENT | PAGE_WRITABLE;
    
    printf("[PMM] Mapped virtual 0x%08X to physical 0x%08X\n", virtual_addr, physical_addr);
    return 1;
}

int pmm_unmap_page(pmm_t* pmm, uint32_t virtual_addr) {
    if (!pmm) return 0;
    
    uint32_t page_index = virtual_addr / PAGE_SIZE;
    if (page_index >= pmm->page_count) return 0;
    
    pmm->page_table[page_index] = 0;
    
    printf("[PMM] Unmapped virtual 0x%08X\n", virtual_addr);
    return 1;
}

uint32_t pmm_get_physical_addr(pmm_t* pmm, uint32_t virtual_addr) {
    if (!pmm) return 0;
    
    uint32_t page_index = virtual_addr / PAGE_SIZE;
    if (page_index >= pmm->page_count) return 0;
    
    uint32_t page_entry = pmm->page_table[page_index];
    if (!(page_entry & PAGE_PRESENT)) return 0;
    
    return (page_entry & ~(PAGE_SIZE - 1)) + (virtual_addr & (PAGE_SIZE - 1));
}

size_t pmm_get_free_memory(pmm_t* pmm) {
    return pmm ? pmm->free_memory : 0;
}

int pmm_defragment(pmm_t* pmm) {
    if (!pmm) return 0;
    
    // Simple defragmentation - compact allocated blocks
    size_t compacted = 0;
    
    for (size_t i = 0; i < pmm->block_count; i++) {
        if (!pmm->blocks[i].allocated) {
            // Remove this block
            for (size_t j = i; j < pmm->block_count - 1; j++) {
                pmm->blocks[j] = pmm->blocks[j + 1];
            }
            pmm->block_count--;
            compacted++;
            i--; // Check this index again
        }
    }
    
    if (compacted > 0) {
        printf("[PMM] Defragmented %zu blocks\n", compacted);
    }
    
    return compacted;
}