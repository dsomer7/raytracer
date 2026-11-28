#include "check.h"
#include "vec3.h"

#include <cmath>
#include <iostream>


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

    // near zero
    CHECK(vec3(1e-9, -1e-9, 0).near_zero());
    CHECK(!vec3(1e-9, 0.1, 0).near_zero());

    // Reflection: a ray going down-right bounces off a floor (normal up) to go up-right.
    vec3 r = reflect(vec3(1, -1, 0), vec3(0, 1, 0));
    CHECK(near(r.x, 1) && near(r.y, 1) && near(r.z, 0));
    static_assert(reflect(vec3(0, -1, 0), vec3(0, 1, 0)).y == 1.0);    

    return report("vec3_test");
}