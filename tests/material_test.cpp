#include "check.h"
#include "hittable.h"
#include "material.h"
#include "vec3.h"

// A hit on a floor at the origin, normal pointing up.
static hit_record floor_hit() {
    hit_record rec;
    rec.p = point3(0, 0, 0);
    rec.normal = vec3(0, 1, 0);
    rec.t = 1.0;
    rec.front_face = true;
    return rec;
}

int main() {
    const hit_record rec = floor_hit();
    const ray incoming(point3(-1, 1, 0), vec3(1, -1, 0));  // coming in at 45°

    // Lambertian: always scatters, from the hit point, away from the surface,
    // with its albedo as attenuation.
    lambertian matte(color(0.2, 0.4, 0.6));
    bool all_ok = true;
    for (int k = 0; k < 10000; ++k) {
        auto s = matte.scatter(incoming, rec);
        all_ok = all_ok && s.has_value() && dot(s->scattered.direction(), rec.normal) >= 0 &&
                 near(s->scattered.origin().y, 0) && near(s->attenuation.y, 0.4);
    }
    CHECK(all_ok);

    // A perfect mirror reflects at the same angle: 45° in, 45° out.
    metal mirror(color(0.9, 0.9, 0.9), 0.0);
    auto m = mirror.scatter(incoming, rec);
    CHECK(m.has_value());
    if (m) {
        vec3 d = unit_vector(m->scattered.direction());
        CHECK(near(d.x, d.y) && d.y > 0 && near(d.z, 0));
    }

    // Fuzz is capped at 1.
    // A ray grazing the surface with maximum fuzz is sometimes absorbed.
    metal rough(color(0.9, 0.9, 0.9), 5.0);
    const ray grazing(point3(-1, 0.01, 0), vec3(1, -0.01, 0));
    int absorbed = 0;
    for (int k = 0; k < 10000; ++k) {
        if (!rough.scatter(grazing, rec)) {
            ++absorbed;
        }
    }
    CHECK(absorbed > 0 && absorbed < 10000);

    return report("material_test");
}