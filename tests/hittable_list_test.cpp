#include "check.h"
#include "hittable_list.h"
#include "sphere.h"

#include <memory>

int main() {
    const ray r(point3(0, 0, 0), vec3(0, 0, -1));
    const double inf = 1e30;

    // An empty list hits nothing.
    hittable_list empty;
    CHECK(!empty.hit(r, 0, inf));

    // Two spheres on the same line. The far one is added first,
    // but the list must still report the near one.
    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0, 0, -5), 0.5));
    world.add(std::make_shared<sphere>(point3(0, 0, -2), 0.5));

    auto rec = world.hit(r, 0, inf);
    CHECK(rec && near(rec->t, 1.5));

    return report("hittable_list_test");
}