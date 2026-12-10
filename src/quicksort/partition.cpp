#include "partition.h"


#include <utility>

int median_of_three(int a, int b, int c) {
    if (a > b) std::swap(a, b);
    if (b > c) std::swap(b, c);
    if (a > b) std::swap(a, b);
    return b;
}

size_t partition(int* data, size_t begin, size_t end, int pivot) {
    size_t left = begin;
    size_t right = end - 1;

    while (true) {
        while (data[left] < pivot) ++left;
        while (data[right] > pivot) --right;

        if (left >= right) return right + 1;

        std::swap(data[left], data[right]);
        ++left;
        --right;
    }
}
