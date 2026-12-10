#include "input.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int index_value(size_t index);

bool usage(const char* program) {
    return fprintf(stderr,
        "Usage: %s -t THREADS [--trace] [--benchmark]\n"
        "       %s -t THREADS --generate N [--pattern random|sorted|reverse|duplicates]"
        " [--seed N] [--trace] [--benchmark]\n"
        "Without --generate, stdin contains N followed by N integers.\n",
        program, program) >= 0 && fflush(stderr) != EOF;
}

bool parse_size(const char* text, size_t& result) {
    if (text[0] < '0' || text[0] > '9') return false;
    errno = 0;
    char* end;
    unsigned long long value = strtoull(text, &end, 10);
    if (errno != 0 || *end != '\0' || value > SIZE_MAX) return false;
    result = static_cast<size_t>(value);
    return true;
}

bool parse_int(const char* text, int& result) {
    errno = 0;
    char* end;
    long value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        value < INT_MIN || value > INT_MAX) return false;
    result = static_cast<int>(value);
    return true;
}

bool read_token(char* token) {
    if (scanf("%63s", token) != 1) return false;
    // Проверяем, что scanf прочитал число целиком
    const int next = getchar();
    if (next == EOF) return !ferror(stdin);
    return isspace(next) != 0;
}

bool valid_pattern(const char* pattern) {
    return strcmp(pattern, "random") == 0 || strcmp(pattern, "sorted") == 0 ||
           strcmp(pattern, "reverse") == 0 || strcmp(pattern, "duplicates") == 0;
}

void generate_data(int* data, size_t count, const char* pattern, unsigned seed) {
    srand(seed);
    for (size_t i = 0; i < count; ++i) {
        if (strcmp(pattern, "sorted") == 0) {
            data[i] = index_value(i);
        } else if (strcmp(pattern, "reverse") == 0) {
            data[i] = index_value(count - 1 - i);
        } else if (strcmp(pattern, "duplicates") == 0) {
            data[i] = rand() % 16;
        } else {
            data[i] = rand() - RAND_MAX / 2;
        }
    }
}

static int index_value(size_t index) {
    if (index > INT_MAX) return INT_MAX;
    return static_cast<int>(index);
}
