#include "bvh.h"
#include "check.h"
#include "hittable_list.h"
#include "interval.h"
#include "material.h"
#include "random.h"
#include "sphere.h"
#include "vec3.h"

#include <memory>

int main() {
    // A cloud of random spheres.
    seed_random(7);
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    hittable_list list;
    for (int k = 0; k < 200; ++k) {
        list.add(std::make_shared<sphere>(random_vec3(-10, 10), random_double(0.1, 1.0), mat));
    }
    const bvh_node bvh(list);

    // The BVH's box is the list's box.
    CHECK(near(bvh.bounding_box().x.min, list.bounding_box().x.min));
    CHECK(near(bvh.bounding_box().y.max, list.bounding_box().y.max));

    // The BVH is only a faster way to search: for any ray it must find
    // exactly the same closest hit as the plain list.
    int same = 0, hits = 0;
    constexpr int rays = 20000;
    for (int k = 0; k < rays; ++k) {
        ray r(random_vec3(-15, 15), random_unit_vector());
        auto a = list.hit(r, interval(0.001, infinity));
        auto b = bvh.hit(r, interval(0.001, infinity));
        if (a.has_value() == b.has_value() && (!a || a->t == b->t)) {
            ++same;
        }
        if (a) {
            ++hits;
        }
    }
    CHECK(same == rays);
    CHECK(hits > rays / 10);  // make sure the test isn't just comparing misses

    // A list with a single object still makes a valid tree.
    hittable_list one;
    one.add(std::make_shared<sphere>(point3(0, 0, -1), 0.5, mat));
    const bvh_node tiny(one);
    CHECK(tiny.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, infinity)).has_value());

    // An empty scene makes an empty tree that nothing hits.
    const bvh_node empty{hittable_list()};
    CHECK(!empty.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, infinity)));

    return report("bvh_test");
}
