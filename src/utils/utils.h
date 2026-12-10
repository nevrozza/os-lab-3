#pragma once

#include <stddef.h>

struct Options {
    size_t threads = 0;
    size_t count = 0;
    size_t seed = 42;
    const char* pattern = "random";
    bool generated = false;
    bool trace = false;
    bool benchmark = false;
    bool help = false;
};

bool parse_options(int argc, char** argv, Options& options);
bool print_result(const int* data, size_t count, size_t threads,
                         double seconds, bool benchmark);
