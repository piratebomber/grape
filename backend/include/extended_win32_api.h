#ifndef EXTENDED_WIN32_API_H
#define EXTENDED_WIN32_API_H

#include <stdint.h>

// GUI APIs
typedef struct { int x, y, width, height; } RECT;
typedef struct { int x, y; } POINT;
typedef void* HWND;
typedef void* HDC;
typedef void* HBRUSH;
typedef void* HPEN;

HWND CreateWindowExA(int ex_style, const char* class_name, const char* window_name, int style, int x, int y, int width, int height, HWND parent, void* menu, void* instance, void* param);
int ShowWindow(HWND hwnd, int cmd_show);
int UpdateWindow(HWND hwnd);
int GetMessage(void* msg, HWND hwnd, int filter_min, int filter_max);
int DispatchMessage(void* msg);
HDC GetDC(HWND hwnd);
int ReleaseDC(HWND hwnd, HDC hdc);
int FillRect(HDC hdc, RECT* rect, HBRUSH brush);
int DrawText(HDC hdc, const char* text, int count, RECT* rect, int format);

// Advanced File APIs
int CopyFileA(const char* existing, const char* new_file, int fail_if_exists);
int MoveFileA(const char* existing, const char* new_file);
int DeleteFileA(const char* filename);
int CreateDirectoryA(const char* path, void* security);
int RemoveDirectoryA(const char* path);
void* FindFirstFileA(const char* filename, void* find_data);
int FindNextFileA(void* find_handle, void* find_data);
int FindClose(void* find_handle);
int GetFileAttributesA(const char* filename);
int SetFileAttributesA(const char* filename, int attributes);

// Networking APIs
typedef struct sockaddr_in {
    short sin_family;
    unsigned short sin_port;
    struct { unsigned long s_addr; } sin_addr;
    char sin_zero[8];
} SOCKADDR_IN;

int WSAStartup(int version, void* wsa_data);
int WSACleanup(void);
int socket(int family, int type, int protocol);
int bind(int socket, void* addr, int addr_len);
int listen(int socket, int backlog);
int accept(int socket, void* addr, int* addr_len);
int connect(int socket, void* addr, int addr_len);
int send(int socket, const void* buf, int len, int flags);
int recv(int socket, void* buf, int len, int flags);
int closesocket(int socket);
int gethostbyname(const char* name);

// Process/Thread APIs
void* CreateThread(void* security, int stack_size, void* start_routine, void* parameter, int flags, int* thread_id);
int WaitForSingleObject(void* handle, int timeout);
int CloseHandle(void* handle);
int GetCurrentProcessId(void);
int GetCurrentThreadId(void);
void Sleep(int milliseconds);

#endif