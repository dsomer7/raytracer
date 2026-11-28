#include "check.h"
#include "material.h"
#include "sphere.h"

#include <memory>

int main() {
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    const sphere s(point3(0, 0, -1), 0.5, mat);
    const double inf = 1e30;

    // Straight at the centre: hits the near side at t = 0.5, z = -0.5.
    auto rec = s.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, infinity));
    CHECK(rec.has_value());
    if (rec) {
        CHECK(near(rec->t, 0.5));
        CHECK(near(rec->p.z, -0.5));
        CHECK(near(rec->normal.z, 1));  // pointing back towards the camera
        CHECK(rec->front_face);
    }

    // Looking away from the sphere: miss. (Lesson 04's hit_sphere got this wrong.)
    CHECK(!s.hit(ray(point3(0, 0, 0), vec3(0, 0, 1)), interval(0, infinity)));

    // Parallel, 0.6 to the side: miss.
    CHECK(!s.hit(ray(point3(0.6, 0, 0), vec3(0, 0, -1)), interval(0, infinity)));

    // The sphere is beyond ray_tmax: miss.
    CHECK(!s.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, 0.4)));

    // A long direction vector: t shrinks, the hit point stays the same.
    auto far = s.hit(ray(point3(0, 0, 0), vec3(0, 0, -10)), interval(0, infinity));
    CHECK(far && near(far->t, 0.05) && near(far->p.z, -0.5));

    // From inside the sphere: we hit the far side, from the inside.
    auto inside = s.hit(ray(point3(0, 0, -1), vec3(0, 0, -1)), interval(0, infinity));
    CHECK(inside.has_value());
    if (inside) {
        CHECK(near(inside->t, 0.5));
        CHECK(!inside->front_face);
        CHECK(near(inside->normal.z, 1));  // flipped: points against the ray
    }

    return report("sphere_test");
}