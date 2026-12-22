#include "metric.h"
#include <stdlib.h>
#include <stdio.h>


Status getStatus(const Metric *m) {
    Status status;
    if (m->value >= m->threshold) {
        status = STATUS_WARNING;
    } else {
        status = STATUS_OK;
    }

    return status;
}


void releaseMetrics(Metric **out) {
    free(*out);
    *out = NULL;
}


int allocateMetrics(Metric **out, int count) {
    if (out == NULL || count <= 0) {
        return 0;
    }

    Metric *metric = calloc(count, sizeof(Metric));

    if (metric == NULL) {
        printf("Memory allocation failed");
        return 0;
    }

    *out = metric;

    return 1;
}