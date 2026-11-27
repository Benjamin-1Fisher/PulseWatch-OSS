#include <stdio.h>
#include "metric.h"


int main(void) {
    Metric metrics[3] = {
        {"CPU", 0.0, 80.0},
        {"RAM", 0.0, 80.0},
        {"DISK", 0.0, 90.0}
    };
    int metricsLen = sizeof(metrics) / sizeof(metrics[0]);

    for (int i = 0; i < metricsLen; i++) {
        printf("Enter value(0-100): ");

        int result = scanf("%lf", &metrics[i].value);

        if (result != 1) {
            printf("Invalid input\n");
            return 1;
        }

        if (metrics[i].value < 0 || metrics[i].value > 100) {
            printf("Invalid input (0-100)");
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
}  