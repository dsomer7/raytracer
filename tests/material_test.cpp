#include "check.h"
#include "hittable.h"
#include "material.h"
#include "vec3.h"

#include <cmath>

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

    // Glass never absorbs, and never changes the colour.
    dielectric glass(1.5);
    auto g = glass.scatter(incoming, rec);
    CHECK(g && near(g->attenuation.x, 1) && near(g->attenuation.y, 1) && near(g->attenuation.z, 1));

    // Straight down into glass: almost everything refracts (goes down, into it),
    // about 4% reflects (goes up).
    const ray straight_down(point3(0, 1, 0), vec3(0, -1, 0));
    int reflected = 0;
    for (int k = 0; k < 10000; ++k) {
        auto s = glass.scatter(straight_down, rec);
        if (s && s->scattered.direction().y > 0) {
            ++reflected;
        }
    }
    CHECK(reflected > 200 && reflected < 600);

    // From inside the glass at a steep angle (60° from the normal):
    // 1.5 * sin(60°) > 1, total internal reflection, every time.
    hit_record inside = rec;
    inside.front_face = false;
    inside.normal = vec3(0, -1, 0);  // stored normal points against the ray
    const ray from_inside(point3(0, -1, 0), vec3(std::sqrt(3.0), 1, 0));
    bool always_reflects = true;
    for (int k = 0; k < 1000; ++k) {
        auto s = glass.scatter(from_inside, inside);
        always_reflects = always_reflects && s && s->scattered.direction().y < 0;
    }
    CHECK(always_reflects);

    // Ordinary materials give off no light.
    CHECK(matte.emitted(0, 0, point3()).length() == 0);

    // A light gives off its colour and reflects nothing.
    diffuse_light lamp(color(4, 3, 2));
    CHECK(near(lamp.emitted(0, 0, point3()).x, 4) && near(lamp.emitted(0, 0, point3()).z, 2));
    CHECK(!lamp.scatter(incoming, rec));

    return report("material_test");
}