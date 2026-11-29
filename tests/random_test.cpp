#include "check.h"
#include "random.h"
#include "vec3.h"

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

    // Random unit vector have length 1, and average out to roughly zero (no direction is preferred)
    vec3 total(0, 0 , 0);
    bool all_unit = true;
    for (int k = 0; k < n; ++k) {
        vec3 v = random_unit_vector();
        all_unit = all_unit && near(v.length(), 1);
        total += v;
    }
    CHECK(all_unit);
    CHECK((total / n).length() < 0.01);

    // Hemisphere vectors are never on the wrong side of the normal
    const vec3 normal(0, 1, 0);
    bool all_above = true;
    for (int k = 0; k < n; ++k) {
        all_above = all_above && dot(random_on_hemisphere(normal), normal) >= 0;
    }
    CHECK(all_above);

    // Points in the unit disk: inside the circle, flat (z = 0), centred on the origin
    vec3 disk_total(0, 0, 0);
    bool all_in_disk = true;
    for (int k = 0; k < n; ++k) {
        vec3 p = random_in_unit_disk();
        all_in_disk = all_in_disk && p.length_squared() < 1 && p.z == 0;
        disk_total += p;
    }
    CHECK(all_in_disk);
    CHECK((disk_total / n).length() < 0.01);

    // The same seed gives the same sequence
    seed_random(42);
    double first = random_double();
    double second = random_double();
    seed_random(42);
    CHECK(random_double() == first);
    CHECK(random_double() == second);

    return report("random_test");
}