#include "memory.h"

bool percentage(const Memory *sample, double *result) {
    if (!sample || !result || !sample->total || sample->available > sample->total)
        return false;
    *result = 100.0 * (double)(sample->total - sample->available) / (double)sample->total;
    return true;
}
