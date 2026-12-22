#include "memory.h"
#include "metric.h"
#include <stdlib.h>
#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

int main(void) {
    Memory m = {0};
    double value;
    CHECK(!percentage(NULL, &value));
    CHECK(!percentage(&m, &value));
    m.total = 100;
    m.available = 101;
    CHECK(!percentage(&m, &value));
    m.available = 20;
    CHECK(percentage(&m, &value) && value == 80);
    Metric ram = {"RAM", value, 80};
    CHECK(getStatus(&ram) == STATUS_WARNING);
    ram.threshold = 81;
    CHECK(getStatus(&ram) == STATUS_OK);
    ram.threshold = 0;
    CHECK(getStatus(&ram) == STATUS_WARNING);
    Metric *array = NULL;
    CHECK(!allocateMetrics(&array, 0));
    CHECK(allocateMetrics(&array, 2));
    releaseMetrics(&array);
    CHECK(!array);
    return EXIT_SUCCESS;
}
