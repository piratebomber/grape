#include "thread_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

tmm_t* tmm_create(void) {
    tmm_t* tmm = malloc(sizeof(tmm_t));
    if (!tmm) return NULL;
    
    tmm->threads = malloc(sizeof(thread_entry_t) * 128);
    tmm->count = 0;
    tmm->capacity = 128;
    tmm->next_thread_id = 1;
    
    if (pthread_mutex_init(&tmm->mutex, NULL) != 0) {
        free(tmm->threads);
        free(tmm);
        return NULL;
    }
    
    printf("[TMM] Thread Management Module initialized\n");
    return tmm;
}

void tmm_destroy(tmm_t* tmm) {
    if (!tmm) return;
    
    // Terminate all threads
    for (size_t i = 0; i < tmm->count; i++) {
        if (tmm->threads[i].state != THREAD_TERMINATED) {
            pthread_cancel(tmm->threads[i].native_thread);
        }
    }
    
    pthread_mutex_destroy(&tmm->mutex);
    free(tmm->threads);
    free(tmm);
    
    printf("[TMM] Thread Management Module destroyed\n");
}

uint32_t tmm_create_thread(tmm_t* tmm, uint32_t vm_id, void* (*entry)(void*), void* arg) {
    if (!tmm || !entry || tmm->count >= tmm->capacity) return 0;
    
    pthread_mutex_lock(&tmm->mutex);
    
    thread_entry_t* thread = &tmm->threads[tmm->count];
    thread->thread_id = tmm->next_thread_id++;
    thread->vm_id = vm_id;
    thread->state = THREAD_READY;
    thread->priority = 5; // Default priority
    thread->stack_base = 0x100000 + (thread->thread_id * 0x10000);
    thread->stack_size = 0x10000; // 64KB stack
    thread->context_id = 0;
    thread->entry_point = entry;
    thread->arg = arg;
    
    // Create native thread
    if (pthread_create(&thread->native_thread, NULL, entry, arg) == 0) {
        thread->state = THREAD_RUNNING;
        tmm->count++;
        
        printf("[TMM] Created thread %u for VM %u\n", thread->thread_id, vm_id);
        
        pthread_mutex_unlock(&tmm->mutex);
        return thread->thread_id;
    }
    
    pthread_mutex_unlock(&tmm->mutex);
    return 0;
}

int tmm_terminate_thread(tmm_t* tmm, uint32_t thread_id) {
    if (!tmm) return 0;
    
    pthread_mutex_lock(&tmm->mutex);
    
    for (size_t i = 0; i < tmm->count; i++) {
        if (tmm->threads[i].thread_id == thread_id) {
            if (tmm->threads[i].state != THREAD_TERMINATED) {
                pthread_cancel(tmm->threads[i].native_thread);
                tmm->threads[i].state = THREAD_TERMINATED;
                
                printf("[TMM] Terminated thread %u\n", thread_id);
            }
            
            pthread_mutex_unlock(&tmm->mutex);
            return 1;
        }
    }
    
    pthread_mutex_unlock(&tmm->mutex);
    return 0;
}

int tmm_suspend_thread(tmm_t* tmm, uint32_t thread_id) {
    if (!tmm) return 0;
    
    pthread_mutex_lock(&tmm->mutex);
    
    thread_entry_t* thread = tmm_get_thread(tmm, thread_id);
    if (thread && thread->state == THREAD_RUNNING) {
        thread->state = THREAD_BLOCKED;
        printf("[TMM] Suspended thread %u\n", thread_id);
        
        pthread_mutex_unlock(&tmm->mutex);
        return 1;
    }
    
    pthread_mutex_unlock(&tmm->mutex);
    return 0;
}

int tmm_resume_thread(tmm_t* tmm, uint32_t thread_id) {
    if (!tmm) return 0;
    
    pthread_mutex_lock(&tmm->mutex);
    
    thread_entry_t* thread = tmm_get_thread(tmm, thread_id);
    if (thread && thread->state == THREAD_BLOCKED) {
        thread->state = THREAD_RUNNING;
        printf("[TMM] Resumed thread %u\n", thread_id);
        
        pthread_mutex_unlock(&tmm->mutex);
        return 1;
    }
    
    pthread_mutex_unlock(&tmm->mutex);
    return 0;
}

thread_entry_t* tmm_get_thread(tmm_t* tmm, uint32_t thread_id) {
    if (!tmm) return NULL;
    
    for (size_t i = 0; i < tmm->count; i++) {
        if (tmm->threads[i].thread_id == thread_id) {
            return &tmm->threads[i];
        }
    }
    return NULL;
}

int tmm_schedule(tmm_t* tmm) {
    if (!tmm) return 0;
    
    pthread_mutex_lock(&tmm->mutex);
    
    // Simple round-robin scheduling
    int scheduled = 0;
    for (size_t i = 0; i < tmm->count; i++) {
        if (tmm->threads[i].state == THREAD_READY) {
            tmm->threads[i].state = THREAD_RUNNING;
            scheduled++;
        }
    }
    
    pthread_mutex_unlock(&tmm->mutex);
    
    if (scheduled > 0) {
        printf("[TMM] Scheduled %d threads\n", scheduled);
    }
    
    return scheduled;
}