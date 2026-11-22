#include "check.h"
#include "random.h"

#include <cmath>

int main() {
    constexpr int n = 100000;

    // Every value is in [0, 1), and the average is close to 0.5.
    double sum = 0.0;
    bool all_in_range = true;
    for (int k = 0; k < n; ++k) {
        double x = random_double();
        all_in_range = all_in_range && 0.0 <= x && x < 1.0;
        sum += x;
    }
    CHECK(all_in_range);
    CHECK(std::fabs(sum / n - 0.5) < 0.01);

    // The ranged version stays in its range and averages to the middle.
    sum = 0.0;
    all_in_range = true;
    for (int k = 0; k < n; ++k) {
        double x = random_double(-2.0, 4.0);
        all_in_range = all_in_range && -2.0 <= x && x < 4.0;
        sum += x;
    }
    CHECK(all_in_range);
    CHECK(std::fabs(sum / n - 1.0) < 0.05);

    return report("random_test");
}