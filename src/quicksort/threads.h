#pragma once

#include <stddef.h>
#include <pthread.h>

struct SortContext {
    int* data;
    size_t limit;
    // Главный поток тоже учитываем в общем бюджете.
    size_t created = 1;
    int create_error;
    bool trace;
    pthread_mutex_t mutex;
};

struct Task {
    SortContext* context;
    size_t begin;
    size_t end;
};

bool reserve_thread(SortContext* ctx);
void record_create_error(SortContext* ctx, int create_error);
void trace_task(const Task* task, const char* event);
