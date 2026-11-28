#include "check.h"
#include "hittable_list.h"
#include "interval.h"
#include "material.h"
#include "sphere.h"

#include <memory>

int main() {
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    const ray r(point3(0, 0, 0), vec3(0, 0, -1));

    // An empty list hits nothing.
    hittable_list empty;
    CHECK(!empty.hit(r, interval(0, infinity)));

    // Two spheres on the same line. The far one is added first,
    // but the list must still report the near one.
    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0, 0, -5), 0.5, mat));
    world.add(std::make_shared<sphere>(point3(0, 0, -2), 0.5, mat));

    auto rec = world.hit(r, interval(0, infinity));
    CHECK(rec && near(rec->t, 1.5));

    return report("hittable_list_test");
}