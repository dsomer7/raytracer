#include "bvh.h"
#include "check.h"
#include "hittable_list.h"
#include "interval.h"
#include "material.h"
#include "random.h"
#include "triangle.h"
#include "vec3.h"

#include <memory>

int main() {
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));

    // A triangle in the plane z = -2, counter-clockwise as seen from the origin.
    const triangle tri(point3(-1, -1, -2), point3(1, -1, -2), point3(0, 1, -2), mat);

    // Straight at it: hit at t = 2, normal towards the camera, front face.
    auto rec = tri.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, infinity));
    CHECK(rec.has_value());
    if (rec) {
        CHECK(near(rec->t, 2));
        CHECK(near(rec->p.z, -2));
        CHECK(near(rec->normal.z, 1));
        CHECK(rec->front_face);
    }

    // Outside each of the three edges: miss.
    CHECK(!tri.hit(ray(point3(0, -1.5, 0), vec3(0, 0, -1)), interval(0, infinity)));  // below
    CHECK(!tri.hit(ray(point3(-0.9, 0.5, 0), vec3(0, 0, -1)), interval(0, infinity)));  // left
    CHECK(!tri.hit(ray(point3(0.9, 0.5, 0), vec3(0, 0, -1)), interval(0, infinity)));   // right

    // Just inside a corner: hit.
    CHECK(tri.hit(ray(point3(-0.95, -0.95, 0), vec3(0, 0, -1)), interval(0, infinity)).has_value());

    // Parallel to the plane: miss. Pointing away: miss. Beyond ray_t: miss.
    CHECK(!tri.hit(ray(point3(0, 0, -1), vec3(1, 0, 0)), interval(0, infinity)));
    CHECK(!tri.hit(ray(point3(0, 0, 0), vec3(0, 0, 1)), interval(0, infinity)));
    CHECK(!tri.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, 1.5)));

    // From behind: still a hit (our triangles are two-sided), but the back face.
    auto back = tri.hit(ray(point3(0, 0, -4), vec3(0, 0, 1)), interval(0, infinity));
    CHECK(back.has_value() && !back->front_face && near(back->normal.z, -1));

    // A triangle lying flat in the xz plane still gets a usable box.
    const triangle floor(point3(-1, 0, -1), point3(1, 0, -1), point3(0, 0, 1), mat);
    CHECK(floor.bounding_box().y.size() > 0);

    // A quad is two triangles that cover the whole parallelogram.
    hittable_list quad;
    add_quad(quad, point3(0, 0, -3), vec3(2, 0, 0), vec3(0, 2, 0), mat);
    CHECK(quad.objects.size() == 2);
    CHECK(quad.hit(ray(point3(0.5, 1.5, 0), vec3(0, 0, -1)), interval(0, infinity)).has_value());
    CHECK(quad.hit(ray(point3(1.5, 0.5, 0), vec3(0, 0, -1)), interval(0, infinity)).has_value());
    CHECK(!quad.hit(ray(point3(2.5, 0.5, 0), vec3(0, 0, -1)), interval(0, infinity)));

    // A BVH over random triangles finds the same hits as the plain list.
    seed_random(3);
    hittable_list soup;
    for (int k = 0; k < 300; ++k) {
        point3 corner = random_vec3(-10, 10);
        soup.add(std::make_shared<triangle>(corner, corner + random_vec3(-2, 2),
                                            corner + random_vec3(-2, 2), mat));
    }
    const bvh_node bvh(soup);
    int same = 0, hits = 0;
    constexpr int rays = 20000;
    for (int k = 0; k < rays; ++k) {
        ray r(random_vec3(-15, 15), random_unit_vector());
        auto x = soup.hit(r, interval(0.001, infinity));
        auto y = bvh.hit(r, interval(0.001, infinity));
        if (x.has_value() == y.has_value() && (!x || x->t == y->t)) {
            ++same;
        }
        if (x) {
            ++hits;
        }
    }
    CHECK(same == rays);
    CHECK(hits > rays / 20);

    return report("triangle_test");
}
