#pragma once

#include "color.h"
#include "hittable.h"
#include "random.h"
#include "ray.h"
#include "vec3.h"

#include <optional>

// What happens when light bounces off a surface
struct scatter_result {
    color attenuation;  // how much of each color survives the bounce
    ray scattered;      // the bounced ray
};

class material {
    public:
        virtual ~material() = default;

        // The bounced ray, or std::nullptr if the ray is absorbed
        virtual std::optional<scatter_result> scatter(const ray& r_in, const hit_record& rec) const = 0;
};

// A matte surface: scatters light in random directions (Lambert's cosine law)
class lambertian : public material {
    public:
        explicit lambertian(const color& albedo) : albedo(albedo) {}

        std::optional<scatter_result> scatter(const ray& /*r_in*/,
                                            const hit_record& rec) const override {
            vec3 scatter_direction = rec.normal + random_unit_vector();

            // If the random vector is almost exactly opposite the normal,
            // the sum is (almost) zero: a ray with no direction. Use the normal instead.
            if (scatter_direction.near_zero()) {
                scatter_direction = rec.normal;
            }

            return scatter_result{albedo, ray(rec.p, scatter_direction)};
        }
    
    private:
        color albedo;
};

// A shiny surface: reflects like a mirror, optionally blurred by a fuzz
class metal : public material {
    public:
        metal(const color& albedo, double fuzz) : albedo(albedo), fuzz(fuzz < 1 ? fuzz : 1) {}

        std::optional<scatter_result> scatter(const ray& r_in, const hit_record& rec) const override {
            vec3 reflected = reflect(r_in.direction(), rec.normal);
            reflected = unit_vector(reflected) + (fuzz * random_unit_vector());

            // Fuzz can push the ray below the surface. Treat that as absorved
            if (dot(reflected, rec.normal) <= 0) {
                return std::nullopt;
            }
            return scatter_result{albedo, ray(rec.p, reflected)};
        }
    
    private:
        color albedo;
        double fuzz;
};