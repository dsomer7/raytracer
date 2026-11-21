#include "check.h"
#include "ray.h"

int main() {
    ray r(point3(1, 2, 3), vec3(0, 0, -1));

    // t = 0 is the origin itself
    CHECK(near(r.at(0).x, 1) && near(r.at(0).y, 2) && near(r.at(0).z, 3));

    // Walking 2 units along -z
    CHECK(near(r.at(2).z, 1));

    // Negative t goes backwads, behind the origin
    CHECK(near(r.at(-1).z, 4));

    // The direction is stared as given, not notmalized
    ray long_ray(point3(0, 0, 0), vec3(0, 0, 10));
    CHECK(near(long_ray.at(1).z, 10));

    return report("ray_test");
}