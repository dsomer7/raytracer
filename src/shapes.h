#pragma once

#include "hittable_list.h"
#include "material.h"
#include "triangle.h"
#include "vec3.h"

#include <cmath>
#include <memory>
#include <numbers>

// A square-based pyramid: base centred on base_center, sides of length size, apex height up.
inline void add_pyramid(hittable_list& list, const point3& base_center, double size, double height,
                        const std::shared_ptr<material>& mat) {
    double h = size / 2;
    point3 p0 = base_center + vec3(-h, 0, h);   // front left
    point3 p1 = base_center + vec3(h, 0, h);    // front right
    point3 p2 = base_center + vec3(h, 0, -h);   // back right
    point3 p3 = base_center + vec3(-h, 0, -h);  // back left
    point3 apex = base_center + vec3(0, height, 0);

    // Corners counter-clockwise as seen from outside, so the normals point outwards.
    list.add(std::make_shared<triangle>(p0, p1, apex, mat));  // front
    list.add(std::make_shared<triangle>(p1, p2, apex, mat));  // right
    list.add(std::make_shared<triangle>(p2, p3, apex, mat));  // back
    list.add(std::make_shared<triangle>(p3, p0, apex, mat));  // left
    add_quad(list, p0, p3 - p0, p1 - p0, mat);               // bottom, facing down
}

// A box from corner a to corner b, made of six quads facing outwards, optionally
// turned by `degrees` around its own vertical centre line.
inline void add_box(hittable_list& list, const point3& a, const point3& b,
                    const std::shared_ptr<material>& mat, double degrees = 0) {
    point3 lo(std::fmin(a.x, b.x), std::fmin(a.y, b.y), std::fmin(a.z, b.z));
    point3 hi(std::fmax(a.x, b.x), std::fmax(a.y, b.y), std::fmax(a.z, b.z));

    // The box's side vectors, turned around the y axis.
    double radians = degrees * std::numbers::pi / 180.0;
    double cos_a = std::cos(radians);
    double sin_a = std::sin(radians);
    vec3 dx = (hi.x - lo.x) * vec3(cos_a, 0, -sin_a);
    vec3 dy(0, hi.y - lo.y, 0);
    vec3 dz = (hi.z - lo.z) * vec3(sin_a, 0, cos_a);

    // The corner the faces start from, chosen so the box turns around its centre.
    point3 center = 0.5 * (lo + hi);
    point3 c = point3(center.x, lo.y, center.z) - 0.5 * dx - 0.5 * dz;  // bottom, -x, -z corner

    add_quad(list, c + dz, dx, dy, mat);            // front  (+z)
    add_quad(list, c + dx + dz, -dz, dy, mat);      // right  (+x)
    add_quad(list, c + dx, -dx, dy, mat);           // back   (-z)
    add_quad(list, c, dz, dy, mat);                 // left   (-x)
    add_quad(list, c + dy + dz, dx, -dz, mat);      // top    (+y)
    add_quad(list, c, dx, dz, mat);                 // bottom (-y)
}
