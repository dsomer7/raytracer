#pragma once

#include "aabb.h"
#include "hittable.h"
#include "interval.h"
#include "material.h"
#include "vec3.h"
#include "ray.h"

#include <optional>
#include <cmath>
#include <algorithm>
#include <memory>
#include <utility>

class sphere : public hittable {
    public: 
        sphere(const point3& center, double radius, std::shared_ptr<material> mat)
            : center(center), radius(std::max(0.0, radius)), mat(std::move(mat)) {
            vec3 rvec(this->radius, this->radius, this->radius);
            bbox = aabb(this->center - rvec, this->center + rvec);
        }

        std::optional<hit_record> hit(const ray& r, interval ray_t) const override {
            vec3 oc = center - r.origin();
            double a = r.direction().length_squared();
            double h = dot(r.direction(), oc);
            double c = oc.length_squared() - radius * radius;

            double discriminant = h * h - a * c;
            if (discriminant < 0) {
                return std::nullopt;
            }

            // Finde the nearest root that lies in the acceptable range.
            double sqrtd = std::sqrt(discriminant);
            double root = (h - sqrtd) / a;
            if (!ray_t.surrounds(root)) {
                root = (h + sqrtd) / a;
                if (!ray_t.surrounds(root)) {
                    return std::nullopt;
                }
            }

            hit_record rec;
            rec.t = root;
            rec.p = r.at(root);
            vec3 outward_normal = (rec.p - center) / radius;
            rec.set_face_normal(r, outward_normal);
            rec.mat = mat.get();
            return rec;
        }

        aabb bounding_box() const override { return bbox; }

    private:
        point3 center;
        double radius;
        std::shared_ptr<material> mat;
        aabb bbox;
};

