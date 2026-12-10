#pragma once

#include <stddef.h>

// 0 при успехе, иначе код ошибки
int parallel_quicksort(int* data, size_t count, size_t max_threads,
                       bool trace);
