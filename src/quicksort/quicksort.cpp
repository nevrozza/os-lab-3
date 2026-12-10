#include "quicksort.h"
#include "partition.h"
#include "threads.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utility>

static void quicksort(SortContext* ctx, size_t begin, size_t end);

int parallel_quicksort(int* data, size_t count, size_t max_threads,
                       bool trace) {
    if (max_threads == 0 || (count != 0 && !data)) {
        fprintf(stderr, "Invalid sorting arguments\n");
        return EINVAL;
    }
    SortContext ctx{};
    ctx.data = data;
    ctx.limit = max_threads;
    ctx.trace = trace;

    int error = pthread_mutex_init(&ctx.mutex, nullptr);
    if (error != 0) {
        fprintf(stderr, "pthread_mutex_init: %s\n", strerror(error));
        return error;
    }

    Task main_task = {&ctx, 0, count};
    trace_task(&main_task, "start");
    quicksort(&ctx, 0, count);
    trace_task(&main_task, "finish");

    const int create_error = ctx.create_error;
    error = pthread_mutex_destroy(&ctx.mutex);
    if (error != 0) {
        fprintf(stderr, "pthread_mutex_destroy: %s\n", strerror(error));
    }
    if (create_error != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(create_error));
        return create_error;
    }
    return error;
}

static void* worker(void* arg) {
    // pthread принимает void*, но мы передаём адрес Task
    const auto* task = static_cast<const Task*>(arg);
    trace_task(task, "start");
    quicksort(task->context, task->begin, task->end);
    trace_task(task, "finish");
    return nullptr;
}

static void quicksort(SortContext* ctx, size_t begin, size_t end) {
    constexpr size_t min_parallel_size = 4096;
    int* data = ctx->data;

    while (end - begin > 1) {
        const int pivot = median_of_three(data[begin], data[begin + (end - begin - 1) / 2],
                                    data[end - 1]);

        const size_t mid = partition(data, begin, end, pivot);

        size_t small_begin = begin, small_end = mid;
        size_t large_begin = mid, large_end = end;
        if (mid - begin > end - mid) {
            std::swap(small_begin, large_begin);
            std::swap(small_end, large_end);
        }

        if (small_end - small_begin >= min_parallel_size && reserve_thread(ctx)) {
            pthread_t thread;
            Task task = {ctx, large_begin, large_end};

            int error = pthread_create(&thread, nullptr, worker, &task);
            if (error == 0) {
                quicksort(ctx, small_begin, small_end);

                error = pthread_join(thread, nullptr);
                if (error != 0) {
                    fprintf(stderr, "pthread_join: %s\n", strerror(error));
                    _Exit(1);
                }
                return;
            }

            record_create_error(ctx, error);
        }

        // Рекурсия для меньшей части, большая остаётся в цикле
        quicksort(ctx, small_begin, small_end);
        begin = large_begin;
        end = large_end;
    }
}
