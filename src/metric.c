#include "metric.h"


Status getStatus(const Metric *m) {
    Status status;
    if (m->value >= m->threshold) {
        status = STATUS_WARNING;
    } else {
        status = STATUS_OK;
    }

    return status;
}