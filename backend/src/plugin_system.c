#include "../include/plugin_system.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MAX_PLUGINS 32

static plugin_info_t plugins[MAX_PLUGINS];
static int plugin_count = 0;

int load_plugin(const char* plugin_path) {
    if (plugin_count >= MAX_PLUGINS) return 0;
    
    // Simulate plugin loading (in real implementation would use dlopen)
    plugin_info_t* plugin = &plugins[plugin_count];
    
    strncpy(plugin->name, "sample_plugin", sizeof(plugin->name) - 1);
    strncpy(plugin->version, "1.0", sizeof(plugin->version) - 1);
    strncpy(plugin->author, "Grape Team", sizeof(plugin->author) - 1);
    strncpy(plugin->description, "Sample plugin", sizeof(plugin->description) - 1);
    plugin->enabled = 1;
    plugin->api = NULL; // Would be loaded from shared library
    
    plugin_count++;
    printf("[PLUGIN] Loaded: %s v%s\n", plugin->name, plugin->version);
    return 1;
}

int unload_plugin(const char* plugin_name) {
    for (int i = 0; i < plugin_count; i++) {
        if (strcmp(plugins[i].name, plugin_name) == 0) {
            if (plugins[i].api && plugins[i].api->cleanup) {
                plugins[i].api->cleanup();
            }
            
            // Shift remaining plugins
            for (int j = i; j < plugin_count - 1; j++) {
                plugins[j] = plugins[j + 1];
            }
            plugin_count--;
            
            printf("[PLUGIN] Unloaded: %s\n", plugin_name);
            return 1;
        }
    }
    return 0;
}

int call_plugin_security_check(const char* operation, void* context) {
    for (int i = 0; i < plugin_count; i++) {
        if (plugins[i].enabled && plugins[i].api && plugins[i].api->security_check) {
            int result = plugins[i].api->security_check(operation, context);
            if (result != 0) {
                printf("[PLUGIN] Security check failed: %s\n", plugins[i].name);
                return result;
            }
        }
    }
    return 0;
}

int call_plugin_api_handler(const char* api_name, void* params) {
    for (int i = 0; i < plugin_count; i++) {
        if (plugins[i].enabled && plugins[i].api && plugins[i].api->handle_api_call) {
            int result = plugins[i].api->handle_api_call(api_name, params);
            if (result != 0) {
                printf("[PLUGIN] API handled by: %s\n", plugins[i].name);
                return result;
            }
        }
    }
    return 0;
}

void call_plugin_debug_hook(const char* event, void* data) {
    for (int i = 0; i < plugin_count; i++) {
        if (plugins[i].enabled && plugins[i].api && plugins[i].api->debug_hook) {
            plugins[i].api->debug_hook(event, data);
        }
    }
}

void list_plugins(void) {
    printf("[PLUGIN] Loaded plugins (%d):\n", plugin_count);
    for (int i = 0; i < plugin_count; i++) {
        printf("  %s v%s - %s [%s]\n", 
               plugins[i].name, plugins[i].version, 
               plugins[i].description, 
               plugins[i].enabled ? "enabled" : "disabled");
    }
}