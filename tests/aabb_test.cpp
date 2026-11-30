#include "aabb.h"
#include "check.h"
#include "interval.h"
#include "ray.h"
#include "vec3.h"

int main() {
    // The box from (-1, -1, -1) to (1, 1, 1), built from corners given in either order.
    const aabb box(point3(1, 1, 1), point3(-1, -1, -1));
    CHECK(near(box.x.min, -1) && near(box.x.max, 1));
    CHECK(near(box.z.min, -1) && near(box.z.max, 1));

    // Straight through the middle: hit.
    CHECK(box.hit(ray(point3(0, 0, 5), vec3(0, 0, -1)), interval(0, infinity)));

    // Passing beside it: miss.
    CHECK(!box.hit(ray(point3(2, 0, 5), vec3(0, 0, -1)), interval(0, infinity)));

    // Pointing away from it: miss.
    CHECK(!box.hit(ray(point3(0, 0, 5), vec3(0, 0, 1)), interval(0, infinity)));

    // The box is beyond ray_t.max: miss.
    CHECK(!box.hit(ray(point3(0, 0, 5), vec3(0, 0, -1)), interval(0, 3)));

    // Diagonal, through a corner region: hit. Diagonal but passing the corner: miss.
    CHECK(box.hit(ray(point3(-5, -5, 0), vec3(1, 1, 0)), interval(0, infinity)));
    CHECK(!box.hit(ray(point3(-5, -3, 0), vec3(1, -1, 0)), interval(0, infinity)));

    // Starting inside the box: hit.
    CHECK(box.hit(ray(point3(0, 0, 0), vec3(1, 2, 3)), interval(0, infinity)));

    // A box enclosing two boxes.
    const aabb both(aabb(point3(0, 0, 0), point3(1, 1, 1)), aabb(point3(4, -2, 0), point3(5, 0, 3)));
    CHECK(near(both.x.min, 0) && near(both.x.max, 5));
    CHECK(near(both.y.min, -2) && near(both.y.max, 1));
    CHECK(near(both.z.min, 0) && near(both.z.max, 3));
    CHECK(both.longest_axis() == 0);

    // A flat box (zero thickness in y) can't be hit: the y slab has no inside.
    // Padding gives it a tiny thickness, and then it can.
    const aabb flat(point3(-1, 0, -1), point3(1, 0, 1));
    const ray down(point3(0.2, 5, 0.3), vec3(0, -1, 0));
    CHECK(!flat.hit(down, interval(0, infinity)));
    CHECK(flat.padded().hit(down, interval(0, infinity)));
    CHECK(near(flat.padded().x.min, -1));  // thick axes are unchanged

    // The default box is empty: nothing hits it.
    CHECK(!aabb().hit(ray(point3(0, 0, 5), vec3(0, 0, -1)), interval(0, infinity)));

    return report("aabb_test");
}