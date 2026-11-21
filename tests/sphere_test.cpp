#include "check.h"
#include "sphere.h"

int main() {
    const point3 center(0, 0, -1);
    const double radius = 0.5;

    // Straight at the centre: hit.
    CHECK(hit_sphere(center, radius, ray(point3(0, 0, 0), vec3(0, 0, -1))));

    // Straight up, the sphere is in front of us: miss.
    CHECK(!hit_sphere(center, radius, ray(point3(0, 0, 0), vec3(0, 1, 0))));

    // Parallel to the z axis, 0.4 to the side: still inside the radius, hit.
    CHECK(hit_sphere(center, radius, ray(point3(0.4, 0, 0), vec3(0, 0, -1))));

    // Parallel, 0.6 to the side: outside the radius, miss.
    CHECK(!hit_sphere(center, radius, ray(point3(0.6, 0, 0), vec3(0, 0, -1))));

    // The direction's length must not matter.
    CHECK(hit_sphere(center, radius, ray(point3(0, 0, 0), vec3(0, 0, -100))));

    // Can be checked at compile time too.
    static_assert(hit_sphere(point3(0, 0, -1), 0.5, ray(point3(0, 0, 0), vec3(0, 0, -1))));

    return report("sphere_test");
}