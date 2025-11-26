#include "grape_bridge.h"
#include <string.h>

// C implementations that call Swift IOSBridge
extern void IOSBridge_storeUserPreference(const char* key, const char* value);
extern void IOSBridge_showAlert(const char* title, const char* message);
extern int IOSBridge_writeToDocuments(const char* filename, const void* data, int size);

void ios_bridge_store_preference(const char* key, const char* value) {
    if (key && value) {
        IOSBridge_storeUserPreference(key, value);
    }
}

void ios_bridge_show_alert(const char* title, const char* message) {
    if (title && message) {
        IOSBridge_showAlert(title, message);
    }
}

int ios_bridge_write_file(const char* filename, const void* data, int size) {
    if (filename && data && size > 0) {
        return IOSBridge_writeToDocuments(filename, data, size);
    }
    return 0;
}