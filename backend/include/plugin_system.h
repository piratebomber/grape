#ifndef PLUGIN_SYSTEM_H
#define PLUGIN_SYSTEM_H

#include <stdint.h>

typedef struct plugin_api {
    int version;
    const char* name;
    
    // Plugin callbacks
    int (*init)(void);
    void (*cleanup)(void);
    int (*handle_api_call)(const char* api_name, void* params);
    int (*security_check)(const char* operation, void* context);
    void (*debug_hook)(const char* event, void* data);
} plugin_api_t;

typedef struct plugin_info {
    char name[64];
    char version[16];
    char author[64];
    char description[256];
    int enabled;
    plugin_api_t* api;
} plugin_info_t;

// Plugin management
int load_plugin(const char* plugin_path);
int unload_plugin(const char* plugin_name);
plugin_info_t* get_plugin_info(const char* plugin_name);
int enable_plugin(const char* plugin_name);
int disable_plugin(const char* plugin_name);
void list_plugins(void);

// Plugin hooks
int call_plugin_security_check(const char* operation, void* context);
int call_plugin_api_handler(const char* api_name, void* params);
void call_plugin_debug_hook(const char* event, void* data);

// Built-in plugins
extern plugin_api_t debugger_plugin;
extern plugin_api_t visualizer_plugin;
extern plugin_api_t logger_plugin;

#endif