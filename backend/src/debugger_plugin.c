#include "../include/plugin_system.h"
#include "../include/translator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t address;
    int enabled;
} breakpoint_t;

static breakpoint_t breakpoints[64];
static int breakpoint_count = 0;
static int step_mode = 0;
static int trace_enabled = 0;

static int debugger_init(void) {
    printf("[DEBUGGER] Initialized\n");
    breakpoint_count = 0;
    step_mode = 0;
    trace_enabled = 0;
    return 0;
}

static void debugger_cleanup(void) {
    printf("[DEBUGGER] Cleanup\n");
    breakpoint_count = 0;
}

static int debugger_handle_api(const char* api_name, void* params) {
    if (strcmp(api_name, "set_breakpoint") == 0) {
        uint32_t* addr = (uint32_t*)params;
        if (breakpoint_count < 64) {
            breakpoints[breakpoint_count].address = *addr;
            breakpoints[breakpoint_count].enabled = 1;
            breakpoint_count++;
            printf("[DEBUGGER] Breakpoint set at 0x%08X\n", *addr);
            return 1;
        }
    } else if (strcmp(api_name, "step") == 0) {
        step_mode = 1;
        printf("[DEBUGGER] Step mode enabled\n");
        return 1;
    } else if (strcmp(api_name, "continue") == 0) {
        step_mode = 0;
        printf("[DEBUGGER] Continue execution\n");
        return 1;
    } else if (strcmp(api_name, "trace") == 0) {
        trace_enabled = !trace_enabled;
        printf("[DEBUGGER] Trace %s\n", trace_enabled ? "enabled" : "disabled");
        return 1;
    }
    return 0;
}

static void debugger_debug_hook(const char* event, void* data) {
    if (strcmp(event, "instruction") == 0) {
        instruction_t* inst = (instruction_t*)data;
        
        if (trace_enabled) {
            printf("[TRACE] IP:0x%08X OP:%d ARG1:0x%08X ARG2:0x%08X\n", 
                   inst->result, inst->op, inst->arg1, inst->arg2);
        }
        
        // Check breakpoints
        for (int i = 0; i < breakpoint_count; i++) {
            if (breakpoints[i].enabled && breakpoints[i].address == inst->result) {
                printf("[DEBUGGER] Breakpoint hit at 0x%08X\n", inst->result);
                step_mode = 1;
                break;
            }
        }
        
        if (step_mode) {
            printf("[DEBUGGER] Step - Press Enter to continue...\n");
            getchar();
        }
    }
}

plugin_api_t debugger_plugin = {
    .version = 1,
    .name = "Debugger",
    .init = debugger_init,
    .cleanup = debugger_cleanup,
    .handle_api_call = debugger_handle_api,
    .security_check = NULL,
    .debug_hook = debugger_debug_hook
};