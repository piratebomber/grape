#ifndef THREAD_MANAGER_H
#define THREAD_MANAGER_H

#include <stdint.h>
#include <pthread.h>

typedef enum {
    THREAD_READY,
    THREAD_RUNNING,
    THREAD_BLOCKED,
    THREAD_TERMINATED
} thread_state_t;

typedef struct {
    uint32_t thread_id;
    uint32_t vm_id;
    thread_state_t state;
    uint32_t priority;
    uint32_t stack_base;
    uint32_t stack_size;
    uint32_t context_id;
    pthread_t native_thread;
    void* (*entry_point)(void*);
    void* arg;
} thread_entry_t;

typedef struct {
    thread_entry_t* threads;
    size_t count;
    size_t capacity;
    uint32_t next_thread_id;
    pthread_mutex_t mutex;
} tmm_t;

tmm_t* tmm_create(void);
void tmm_destroy(tmm_t* tmm);
uint32_t tmm_create_thread(tmm_t* tmm, uint32_t vm_id, void* (*entry)(void*), void* arg);
int tmm_terminate_thread(tmm_t* tmm, uint32_t thread_id);
int tmm_suspend_thread(tmm_t* tmm, uint32_t thread_id);
int tmm_resume_thread(tmm_t* tmm, uint32_t thread_id);
thread_entry_t* tmm_get_thread(tmm_t* tmm, uint32_t thread_id);
int tmm_schedule(tmm_t* tmm);

#endif