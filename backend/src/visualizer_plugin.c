#include "../include/plugin_system.h"
#include "../include/sandbox.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t address;
    int access_count;
    char operation[32];
} memory_access_t;

static memory_access_t memory_map[1024];
static int memory_access_count = 0;
static FILE* viz_output = NULL;

static int visualizer_init(void) {
    printf("[VISUALIZER] Initialized\n");
    viz_output = fopen("grape_visualization.json", "w");
    if (viz_output) {
        fprintf(viz_output, "{\n  \"execution_trace\": [\n");
    }
    memory_access_count = 0;
    return 0;
}

static void visualizer_cleanup(void) {
    if (viz_output) {
        fprintf(viz_output, "\n  ],\n  \"memory_map\": [\n");
        
        for (int i = 0; i < memory_access_count; i++) {
            fprintf(viz_output, "    {\"address\": \"0x%08X\", \"count\": %d, \"op\": \"%s\"}%s\n",
                   memory_map[i].address, memory_map[i].access_count, 
                   memory_map[i].operation, i < memory_access_count - 1 ? "," : "");
        }
        
        fprintf(viz_output, "  ]\n}\n");
        fclose(viz_output);
    }
    printf("[VISUALIZER] Cleanup - visualization saved\n");
}

static int visualizer_handle_api(const char* api_name, void* params) {
    if (strcmp(api_name, "dump_memory") == 0) {
        vm_state_t* vm = (vm_state_t*)params;
        if (vm && viz_output) {
            fprintf(viz_output, "    {\"event\": \"memory_dump\", \"size\": %zu},\n", vm->memory_size);
            printf("[VISUALIZER] Memory dump recorded\n");
            return 1;
        }
    } else if (strcmp(api_name, "save_state") == 0) {
        if (viz_output) {
            fprintf(viz_output, "    {\"event\": \"state_save\", \"timestamp\": %ld},\n", time(NULL));
            printf("[VISUALIZER] State saved\n");
            return 1;
        }
    }
    return 0;
}

static void visualizer_debug_hook(const char* event, void* data) {
    if (!viz_output) return;
    
    if (strcmp(event, "instruction") == 0) {
        instruction_t* inst = (instruction_t*)data;
        fprintf(viz_output, "    {\"event\": \"instruction\", \"op\": %d, \"args\": [%u, %u]},\n",
               inst->op, inst->arg1, inst->arg2);
    } else if (strcmp(event, "memory_access") == 0) {
        uint32_t* addr = (uint32_t*)data;
        
        // Track memory access patterns
        int found = 0;
        for (int i = 0; i < memory_access_count; i++) {
            if (memory_map[i].address == *addr) {
                memory_map[i].access_count++;
                found = 1;
                break;
            }
        }
        
        if (!found && memory_access_count < 1024) {
            memory_map[memory_access_count].address = *addr;
            memory_map[memory_access_count].access_count = 1;
            strncpy(memory_map[memory_access_count].operation, event, 31);
            memory_access_count++;
        }
        
        fprintf(viz_output, "    {\"event\": \"memory_access\", \"address\": \"0x%08X\"},\n", *addr);
    } else if (strcmp(event, "api_call") == 0) {
        char* api_name = (char*)data;
        fprintf(viz_output, "    {\"event\": \"api_call\", \"name\": \"%s\"},\n", api_name);
    }
}

plugin_api_t visualizer_plugin = {
    .version = 1,
    .name = "Visualizer",
    .init = visualizer_init,
    .cleanup = visualizer_cleanup,
    .handle_api_call = visualizer_handle_api,
    .security_check = NULL,
    .debug_hook = visualizer_debug_hook
};