#ifndef STDLIB_H
#define STDLIB_H

#include "stddef.h"
#include "stdint.h"

// Basic standard library functions for RISC-V bare metal environment
void abort(void);
void exit(int status);
int abs(int j);
long labs(long j);
long long llabs(long long j);
int atoi(const char *nptr);
long atol(const char *nptr);
long long atoll(const char *nptr);

// Memory management (if needed)
void *malloc(size_t size);
void free(void *ptr);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *ptr, size_t size);

#endif
