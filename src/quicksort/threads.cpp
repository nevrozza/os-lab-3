#include "threads.h"

#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>

bool reserve_thread(SortContext* ctx) {
    pthread_mutex_lock(&ctx->mutex);
    const bool available = ctx->created < ctx->limit && ctx->create_error == 0;
    if (available) ++ctx->created;
    pthread_mutex_unlock(&ctx->mutex);
    return available;
}

void record_create_error(SortContext* ctx, int create_error) {
    pthread_mutex_lock(&ctx->mutex);
    if (ctx->create_error == 0) {
        ctx->create_error = create_error;
    }
    pthread_mutex_unlock(&ctx->mutex);
}

void trace_task(const Task* task, const char* event) {
    if (!task->context->trace) return;
    const long tid = syscall(SYS_gettid);
    if (tid == -1) {
        perror("gettid");
        return;
    }
    fprintf(stderr, "%s PID=%ld TID=%ld range=[%zu,%zu)\n",
            event, static_cast<long>(getpid()), tid, task->begin, task->end);
    fflush(stderr);
}
