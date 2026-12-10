#pragma once
#include <stddef.h>

bool usage(const char* program);
bool parse_size(const char* text, size_t& result);
bool parse_int(const char* text, int& result);
bool read_token(char* token);
bool valid_pattern(const char* pattern);
void generate_data(int* data, size_t count, const char* pattern, unsigned seed);
