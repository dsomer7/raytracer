#pragma once

#include "hittable.h"
#include "vec3.h"
#include "ray.h"

#include <optional>
#include <cmath>
#include <algorithm>

class sphere : public hittable {
    public: 
        sphere(const point3& center, double radius) : center(center), radius(std::max(0.0, radius)) {}

        std::optional<hit_record> hit(const ray& r, double ray_tmin, double ray_tmax) const override {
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
            if (root <= ray_tmin || root >= ray_tmax) {
                root = (h + sqrtd) / a;
                if (root <= ray_tmin || root >= ray_tmax) {
                    return std::nullopt;
                }
            }

            hit_record rec;
            rec.t = root;
            rec.p = r.at(root);
            vec3 outward_normal = (rec.p - center) / radius;
            rec.set_face_normal(r, outward_normal);
            return rec;
        }
    
    private:
        point3 center;
        double radius;
};

