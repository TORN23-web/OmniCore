#pragma once
#include "types.h"

namespace std {
    void* memset(void* dest, int ch, size_t count);
    void* memcpy(void* dest, const void* src, size_t count);
    void* memmove(void* dest, const void* src, size_t count);
    int memcmp(const void* a, const void* b, size_t count);
    size_t strlen(const char* str);
    char* strcpy(char* dest, const char* src);
    char* strncpy(char* dest, const char* src, size_t n);
    int strcmp(const char* a, const char* b);
    char* strcat(char* dest, const char* src);
    char* itoa(int value, char* buf, int base = 10);
    int atoi(const char* str);
}
