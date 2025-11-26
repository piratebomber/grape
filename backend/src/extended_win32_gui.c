#include "../include/extended_win32_api.h"
#include "../include/security_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int window_counter = 1000;
static int dc_counter = 2000;

// GUI API implementations
HWND CreateWindowExA(int ex_style, const char* class_name, const char* window_name, int style, int x, int y, int width, int height, HWND parent, void* menu, void* instance, void* param) {
    printf("[GUI] CreateWindow: %s (%dx%d at %d,%d)\n", window_name ? window_name : "Untitled", width, height, x, y);
    
    // Translate to iOS view creation
    ios_create_view(window_name, x, y, width, height);
    
    return (HWND)(intptr_t)(++window_counter);
}

int ShowWindow(HWND hwnd, int cmd_show) {
    printf("[GUI] ShowWindow: %p, cmd=%d\n", hwnd, cmd_show);
    ios_show_view((int)(intptr_t)hwnd, cmd_show);
    return 1;
}

int UpdateWindow(HWND hwnd) {
    printf("[GUI] UpdateWindow: %p\n", hwnd);
    ios_update_view((int)(intptr_t)hwnd);
    return 1;
}

HDC GetDC(HWND hwnd) {
    printf("[GUI] GetDC: %p\n", hwnd);
    return (HDC)(intptr_t)(++dc_counter);
}

int ReleaseDC(HWND hwnd, HDC hdc) {
    printf("[GUI] ReleaseDC: %p, %p\n", hwnd, hdc);
    return 1;
}

int FillRect(HDC hdc, RECT* rect, HBRUSH brush) {
    if (rect) {
        printf("[GUI] FillRect: (%d,%d,%d,%d)\n", rect->x, rect->y, rect->width, rect->height);
        ios_fill_rect(rect->x, rect->y, rect->width, rect->height, (int)(intptr_t)brush);
    }
    return 1;
}

int DrawText(HDC hdc, const char* text, int count, RECT* rect, int format) {
    printf("[GUI] DrawText: '%s'\n", text ? text : "");
    if (text && rect) {
        ios_draw_text(text, rect->x, rect->y, rect->width, rect->height);
    }
    return count;
}

int GetMessage(void* msg, HWND hwnd, int filter_min, int filter_max) {
    // Simulate message pump
    static int msg_count = 0;
    if (++msg_count > 100) return 0; // WM_QUIT
    
    ios_process_events();
    return 1;
}

int DispatchMessage(void* msg) {
    printf("[GUI] DispatchMessage\n");
    return 1;
}

// iOS GUI bridge functions
extern void ios_create_view(const char* title, int x, int y, int width, int height);
extern void ios_show_view(int view_id, int show);
extern void ios_update_view(int view_id);
extern void ios_fill_rect(int x, int y, int width, int height, int color);
extern void ios_draw_text(const char* text, int x, int y, int width, int height);
extern void ios_process_events(void);