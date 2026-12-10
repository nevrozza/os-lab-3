#include "utils.h"
#include "input/input.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

bool parse_options(int argc, char** argv, Options& options) {
    bool generation_options = false;
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (strcmp(arg, "-t") == 0 || strcmp(arg, "--threads") == 0) {
            if (++i == argc || !parse_size(argv[i], options.threads) || options.threads == 0) {
                return false;
            }
        } else if (strcmp(arg, "--generate") == 0) {
            if (++i == argc || !parse_size(argv[i], options.count)) {
                return false;
            }
            options.generated = true;
        } else if (strcmp(arg, "--seed") == 0) {
            if (++i == argc || !parse_size(argv[i], options.seed) || options.seed > UINT_MAX) {
                return false;
            }
            generation_options = true;
        } else if (strcmp(arg, "--pattern") == 0) {
            if (++i == argc || !valid_pattern(argv[i])) {
                return false;
            }
            options.pattern = argv[i];
            generation_options = true;
        } else if (strcmp(arg, "--trace") == 0) {
            options.trace = true;
        } else if (strcmp(arg, "--benchmark") == 0) {
            options.benchmark = true;
        } else if (strcmp(arg, "--help") == 0) {
            options.help = true;
            return true;
        } else {
            return false;
        }
    }

    if (options.threads == 0 || (generation_options && !options.generated) || (options.trace && options.benchmark)) {
        return false;
    }
    return true;
}

bool print_result(const int* data, size_t count, size_t threads,
                         double seconds, bool benchmark) {
    if (fprintf(stderr, "seconds=%.9f limit=%zu\n",
                seconds, threads) < 0 || fflush(stderr) == EOF) {
        return false;
    }

    if (benchmark) {
        if (printf("%.9f\n", seconds) < 0) {
            perror("printf");
            return false;
        }
    } else {
        for (size_t i = 0; i < count; ++i) {
            const char* separator = "";
            if (i != 0) separator = " ";
            if (printf("%s%d", separator, data[i]) < 0) {
                perror("printf");
                return false;
            }
        }
        if (putchar('\n') == EOF) {
            perror("putchar");
            return false;
        }
    }
    if (fflush(stdout) == EOF) {
        perror("fflush");
        return false;
    }
    return true;
}
