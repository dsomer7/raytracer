#pragma once

#include "aabb.h"
#include "interval.h"
#include "ray.h"
#include "vec3.h"

#include <optional>

class material;

// Everything we know about one ray-object intersection
struct hit_record {
    point3 p;                       // where the ray hit
    vec3 normal;                    // unit length, always points against the ray
    const material* mat = nullptr;  // the surface's material (not owned)
    double t = 0.0;                 // ray parameter at the hit: p == r.at(t)
    double u = 0.0;                 // texture coordinates of the hit point
    double v = 0.0;
    bool front_face = false;        // did the ray hit the outside of the surface?

    // outward_normal must have unit length.
    void set_face_normal(const ray& r, const vec3& outward_normal) {
        front_face = dot(r.direction(), outward_normal) < 0;
        normal = front_face ? outward_normal : -outward_normal;
    }
};

// The interface every object in a scene implements
class hittable {
    public:
        virtual ~hittable() = default;

        // The closest hit with ray_tmin < t < ray_tmax, or std::nullopt if there is none
        virtual std::optional<hit_record> hit(const ray& r, interval ray_t) const = 0;

        // A box that contains the whole object
        virtual aabb bounding_box() const = 0;
};