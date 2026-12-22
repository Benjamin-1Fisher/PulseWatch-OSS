#include <stdio.h>
#include <stdlib.h>
#include "metric.h"


int main(void) {
    int metricsLen = 3;
    Metric *metrics = NULL;
    int res = allocateMetrics(&metrics, metricsLen);
    
    if (res == 0) {
        printf("Memory allocation failed");
        return 1;
    }

    metrics[0] = (Metric){"CPU", 0.0, 80.0};
    metrics[1] = (Metric){"RAM", 0.0, 80.0};
    metrics[2] = (Metric){"DISK", 0.0, 90.0};

    Metric *temp = realloc(metrics, 4 * sizeof(Metric));

    if (temp == NULL) {
        releaseMetrics(&metrics);
        return 1;
    }

    metricsLen = 4;
    metrics = temp;
    
    metrics[3] = (Metric){"NET", 0.0, 80.0};

    for (int i = 0; i < metricsLen; i++) {
        printf("Enter value(0-100): ");

        int result = scanf("%lf", &metrics[i].value);

        if (result != 1) {
            printf("Invalid input\n");
            releaseMetrics(&metrics);
            return 1;
        }

        if (metrics[i].value < 0 || metrics[i].value > 100) {
            printf("Invalid input (0-100)");
            releaseMetrics(&metrics);
            return 1;
        }

        printf("Metric: %s\n", metrics[i].name);
        printf("value: %.2f%%\n", metrics[i].value);
        printf("threshold: %.2f%%\n", metrics[i].threshold);

        Status status = getStatus(&metrics[i]);

        if (status == STATUS_WARNING) {
            printf("Status: Warning\n");
        } else {
            printf("Status: Ok\n");
        }
        printf("\n");
    }
    releaseMetrics(&metrics);
    return 0;
}  