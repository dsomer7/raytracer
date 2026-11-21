#include "vec3.h"

#include <cmath>
#include <iostream>

// A tiny test helper. We don't use assert(): Release builds define NDEBUG,
// which removes every assert() — the test would silently check nothing.
static int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK failed: " #cond \
                      << '\n';                                                   \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int main() {
    // Compile-time checks: if one is false, the file doesn't even compile.
    static_assert(dot(vec3(1, 0, 0), vec3(0, 1, 0)) == 0.0);
    static_assert((vec3(1, 2, 3) + vec3(4, 5, 6)).z == 9.0);

    // Arithmetic
    vec3 a(1, 2, 3);
    vec3 b(4, 5, 6);
    CHECK(near((a - b).x, -3));
    CHECK(near((2.0 * a).y, 4));
    CHECK(near((a / 2.0).z, 1.5));

    // Dot product: 1*4 + 2*5 + 3*6 = 32
    CHECK(near(dot(a, b), 32));

    // Cross product of the x and y axes is the z axis
    vec3 z = cross(vec3(1, 0, 0), vec3(0, 1, 0));
    CHECK(near(z.x, 0) && near(z.y, 0) && near(z.z, 1));

    // Length and unit vectors
    CHECK(near(vec3(3, 4, 0).length(), 5));
    CHECK(near(unit_vector(vec3(10, 0, 0)).x, 1));
    CHECK(near(unit_vector(b).length(), 1));

    if (failures == 0) {
        std::cout << "vec3_test: all checks passed\n";
    }
    return failures == 0 ? 0 : 1;
}