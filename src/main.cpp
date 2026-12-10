#include "quicksort/quicksort.h"
#include "input/input.h"
#include "utils/utils.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char** argv) {
    Options options;
    if (!parse_options(argc, argv, options)) {
        usage(argv[0]);
        return 1;
    }
    if (options.help) {
        if (!usage(argv[0])) return 1;
        return 0;
    }

    char token[64];
    if (!options.generated && (!read_token(token) || !parse_size(token, options.count))) {
        fprintf(stderr, "Invalid array size\n");
        return 1;
    }

    if (options.count > SIZE_MAX / sizeof(int)) {
        fprintf(stderr, "Array is too large\n");
        return 1;
    }
    int* data = nullptr;
    if (options.count != 0) {
        data = static_cast<int*>(malloc(options.count * sizeof(int)));
        if (data == nullptr) {
            perror("malloc");
            return 1;
        }
    }

    if (options.generated) {
        generate_data(data, options.count, options.pattern, static_cast<unsigned>(options.seed));
    } else {
        for (size_t i = 0; i < options.count; ++i) {
            if (!read_token(token) || !parse_int(token, data[i])) {
                fprintf(stderr, "Invalid or missing integer at index %zu\n", i);
                free(data);
                return 1;
            }
        }
    }

    timespec start, finish;
    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
        perror("clock_gettime");
        free(data);
        return 1;
    }

    const int error = parallel_quicksort(data, options.count, options.threads, options.trace);

    if (clock_gettime(CLOCK_MONOTONIC, &finish) != 0) {
        perror("clock_gettime");
        free(data);
        return 1;
    }
    if (error != 0) {
        free(data);
        return 1;
    }

    const double seconds = static_cast<double>(finish.tv_sec - start.tv_sec)
                   + static_cast<double>(finish.tv_nsec - start.tv_nsec) / 1e9;

    const bool ok = print_result(data, options.count, options.threads,
                                 seconds, options.benchmark);
    free(data);
    if (!ok) return 1;
    return 0;
}
