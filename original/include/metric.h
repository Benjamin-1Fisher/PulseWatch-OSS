#ifndef METRIC_H
#define METRIC_H


typedef struct Metric {
    char name[16];
    double value;
    double threshold;
} Metric;


typedef enum {
    STATUS_OK,
    STATUS_WARNING
} Status;

Status getStatus(const Metric *m);

void releaseMetrics(Metric **out);

int allocateMetrics(Metric **out, int count);
#endif