#pragma once

#include "aabb.h"
#include "hittable.h"
#include "hittable_list.h"
#include "interval.h"
#include "material.h"
#include "ray.h"
#include "vec3.h"

#include <cmath>
#include <memory>
#include <optional>
#include <utility>

// A triangle with corners a, b, c. Seen from the side where a -> b -> c goes
// counter-clockwise, its normal points towards you. Flat, or smooth-shaded when it is
// given a normal for each corner.
class triangle final : public hittable {
    public:
        triangle(const point3& a, const point3& b, const point3& c, std::shared_ptr<material> mat)
            : a(a), edge1(b - a), edge2(c - a), mat(std::move(mat)) {
            normal = unit_vector(cross(edge1, edge2));
            bbox = aabb(aabb(a, b), aabb(c, c)).padded();
        }

        // A smooth triangle: the shading normal is blended from the corner normals.
        triangle(const point3& a, const point3& b, const point3& c, const vec3& normal_a,
                 const vec3& normal_b, const vec3& normal_c, std::shared_ptr<material> mat)
            : triangle(a, b, c, std::move(mat)) {
            smooth = true;
            corner_normals[0] = normal_a;
            corner_normals[1] = normal_b;
            corner_normals[2] = normal_c;
        }

        // Möller–Trumbore: solve  origin + t·direction = a + u·edge1 + v·edge2  for t, u, v.
        std::optional<hit_record> hit(const ray& r, interval ray_t) const override {
            vec3 pvec = cross(r.direction(), edge2);
            double det = dot(edge1, pvec);

            // det ≈ 0: the ray is parallel to the triangle's plane.
            if (std::fabs(det) < 1e-12) {
                return std::nullopt;
            }
            double inv_det = 1.0 / det;

            vec3 tvec = r.origin() - a;
            double u = dot(tvec, pvec) * inv_det;
            if (u < 0 || u > 1) {
                return std::nullopt;
            }

            vec3 qvec = cross(tvec, edge1);
            double v = dot(r.direction(), qvec) * inv_det;
            if (v < 0 || u + v > 1) {
                return std::nullopt;
            }

            double t = dot(edge2, qvec) * inv_det;
            if (!ray_t.surrounds(t)) {
                return std::nullopt;
            }

            hit_record rec;
            rec.t = t;
            rec.p = r.at(t);
            rec.mat = mat.get();

            // Which side was hit is decided by the real, geometric normal...
            rec.front_face = dot(r.direction(), normal) < 0;
            // ...but a smooth triangle shades with the blended corner normals.
            vec3 shading_normal = normal;
            if (smooth) {
                double w = 1 - u - v;
                shading_normal = unit_vector(w * corner_normals[0] + u * corner_normals[1] +
                                             v * corner_normals[2]);
                // Keep it on the same side as the geometric normal, in case the file's
                // normals and the corner order disagree.
                if (dot(shading_normal, normal) < 0) {
                    shading_normal = -shading_normal;
                }
            }
            rec.normal = rec.front_face ? shading_normal : -shading_normal;

            // Texture coordinates: the corners' coordinates, blended like the normals.
            // (u and v here are the barycentric coordinates from above.)
            double w = 1 - u - v;
            rec.u = w * corner_u[0] + u * corner_u[1] + v * corner_u[2];
            rec.v = w * corner_v[0] + u * corner_v[1] + v * corner_v[2];
            return rec;
        }

        aabb bounding_box() const override { return bbox; }

        // Sets the texture coordinates (u, v) of the three corners.
        void set_texture_coords(double u_a, double v_a, double u_b, double v_b, double u_c, double v_c) {
            corner_u[0] = u_a;
            corner_v[0] = v_a;
            corner_u[1] = u_b;
            corner_v[1] = v_b;
            corner_u[2] = u_c;
            corner_v[2] = v_c;
        }

    private:
        point3 a;      // first corner
        vec3 edge1;    // b - a
        vec3 edge2;    // c - a
        vec3 normal;   // unit length, from the corner order
        bool smooth = false;
        vec3 corner_normals[3];  // used only when smooth
        double corner_u[3] = {0, 1, 0};  // texture coordinates of the corners; by default
        double corner_v[3] = {0, 0, 1};  // (0,0), (1,0), (0,1): the barycentric coordinates
        std::shared_ptr<material> mat;
        aabb bbox;
};

// A parallelogram as two triangles: corner q, with sides u and v.
// Texture coordinates run from (0, 0) at q to (1, 1) at the opposite corner.
inline void add_quad(hittable_list& list, const point3& q, const vec3& u, const vec3& v,
                     const std::shared_ptr<material>& mat) {
    auto first = std::make_shared<triangle>(q, q + u, q + u + v, mat);
    first->set_texture_coords(0, 0, 1, 0, 1, 1);
    auto second = std::make_shared<triangle>(q, q + u + v, q + v, mat);
    second->set_texture_coords(0, 0, 1, 1, 0, 1);
    list.add(first);
    list.add(second);
}
