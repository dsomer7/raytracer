#pragma once

#include "interval.h"
#include "ray.h"
#include "vec3.h"

#include <utility>

// An axis-aligned bounding box: the box between two corners, with sides parallel to the axes.
struct aabb {
    interval x, y, z;  // the box's extent along each axis; all empty by default

    constexpr aabb() = default;
    constexpr aabb(const interval& x, const interval& y, const interval& z) : x(x), y(y), z(z) {}

    // The box with corners a and b (in any order).
    constexpr aabb(const point3& a, const point3& b)
        : x(a.x <= b.x ? interval(a.x, b.x) : interval(b.x, a.x)),
          y(a.y <= b.y ? interval(a.y, b.y) : interval(b.y, a.y)),
          z(a.z <= b.z ? interval(a.z, b.z) : interval(b.z, a.z)) {}

    // The smallest box that contains both boxes.
    constexpr aabb(const aabb& a, const aabb& b)
        : x(interval(a.x, b.x)), y(interval(a.y, b.y)), z(interval(a.z, b.z)) {}

    // The same box, but no thinner than delta along any axis. A flat object
    // (a triangle lying in the xz plane, say) would otherwise have a box of zero thickness.
    constexpr aabb padded(double delta = 0.0001) const {
        return aabb(x.size() < delta ? x.expand(delta) : x,
                    y.size() < delta ? y.expand(delta) : y,
                    z.size() < delta ? z.expand(delta) : z);
    }

    // 0 = x, 1 = y, 2 = z
    constexpr const interval& axis_interval(int axis) const {
        if (axis == 1) return y;
        if (axis == 2) return z;
        return x;
    }

    // The axis along which the box is longest.
    constexpr int longest_axis() const {
        if (x.size() > y.size()) {
            return x.size() > z.size() ? 0 : 2;
        }
        return y.size() > z.size() ? 1 : 2;
    }

    // Does the ray pass through the box for some t inside ray_t? (The "slab" method.)
    constexpr bool hit(const ray& r, interval ray_t) const {
        const point3& origin = r.origin();
        const vec3& direction = r.direction();

        for (int axis = 0; axis < 3; ++axis) {
            const interval& slab = axis_interval(axis);
            const double inverse_direction = 1.0 / direction[axis];

            // Where the ray crosses the two planes of this axis' slab.
            double t0 = (slab.min - origin[axis]) * inverse_direction;
            double t1 = (slab.max - origin[axis]) * inverse_direction;

            // Going in the negative direction, the ray meets the max plane first.
            // (Swapping by the direction's sign, not by comparing t0 and t1,
            // keeps an empty box empty: see the lesson.)
            if (inverse_direction < 0) {
                std::swap(t0, t1);
            }

            // Keep only the part of ray_t that is inside this slab too.
            if (t0 > ray_t.min) ray_t.min = t0;
            if (t1 < ray_t.max) ray_t.max = t1;

            if (ray_t.max <= ray_t.min) {
                return false;
            }
        }
        return true;
    }
};