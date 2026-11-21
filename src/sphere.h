#pragma once

#include "vec3.h"
#include "ray.h"

// Does the ray hit the sphere? Solves the quadratic
// dot(d, d) t² - 2 dot(d, C - Q) t + dot(C - Q, C - Q) - r² = 0
// and check wether it has real solutions.
constexpr bool hit_sphere(const point3& center, double radius, const ray& r) {
    vec3 oc = center - r.origin();
    double a = dot(r.direction(), r.direction());
    double b = -2.0 * dot(r.direction(), oc);
    double c = dot(oc, oc) - radius * radius;
    double discriminant = b * b - 4 * a * c;
    return discriminant >= 0;
}