#ifndef PW_MEMORY_H
#define PW_MEMORY_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint64_t total, available, uptime;
    const char *system, *source;
} Memory;

bool collect(Memory *out);
bool percentage(const Memory *sample, double *result);
#endif
