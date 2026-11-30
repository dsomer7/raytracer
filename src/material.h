#pragma once

#include "color.h"
#include "hittable.h"
#include "random.h"
#include "ray.h"
#include "texture.h"
#include "vec3.h"

#include <cmath>
#include <memory>
#include <optional>
#include <utility>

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

        // The light the surface gives off by itself. Most materials give off none.
        virtual color emitted(double /*u*/, double /*v*/, const point3& /*p*/) const {
            return color(0, 0, 0);
        }
};

// A matte surface: scatters light in random directions (Lambert's cosine law)
class lambertian : public material {
    public:
        explicit lambertian(const color& albedo) : albedo(albedo) {}
        explicit lambertian(std::shared_ptr<texture> tex) : tex(std::move(tex)) {}

        std::optional<scatter_result> scatter(const ray& /*r_in*/,
                                            const hit_record& rec) const override {
            vec3 scatter_direction = rec.normal + random_unit_vector();

            // If the random vector is almost exactly opposite the normal,
            // the sum is (almost) zero: a ray with no direction. Use the normal instead.
            if (scatter_direction.near_zero()) {
                scatter_direction = rec.normal;
            }

            color attenuation = tex ? tex->value(rec.u, rec.v, rec.p) : albedo;
            return scatter_result{attenuation, ray(rec.p, scatter_direction)};
        }

    private:
        color albedo;                  // used when there's no texture
        std::shared_ptr<texture> tex;  // nullptr for a plain colour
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

// Glass, water, diamond: lets light through, bending it
// Glass, water, diamond: refracts when it can, reflects when it must,
// and sometimes reflects anyway (more at grazing angles).
class dielectric : public material {
public:
    // refraction_index: of the material relative to its surroundings
    // (1.5 for glass in air, 1.33 for water).
    explicit dielectric(double refraction_index) : refraction_index(refraction_index) {}

    std::optional<scatter_result> scatter(const ray& r_in,
                                          const hit_record& rec) const override {
        // Entering the material from outside, or leaving it from inside?
        double ri = rec.front_face ? (1.0 / refraction_index) : refraction_index;

        vec3 unit_direction = unit_vector(r_in.direction());
        double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
        double sin_theta = std::sqrt(1.0 - cos_theta * cos_theta);

        bool cannot_refract = ri * sin_theta > 1.0;  // total internal reflection
        vec3 direction;
        if (cannot_refract || reflectance(cos_theta, ri) > random_double()) {
            direction = reflect(unit_direction, rec.normal);
        } else {
            direction = refract(unit_direction, rec.normal, ri);
        }

        // Clear glass absorbs nothing.
        return scatter_result{color(1.0, 1.0, 1.0), ray(rec.p, direction)};
    }

private:
    double refraction_index;

    // Schlick's approximation: the fraction of light reflected at this angle.
    static double reflectance(double cosine, double ri) {
        double r0 = (1 - ri) / (1 + ri);
        r0 = r0 * r0;
        return r0 + (1 - r0) * std::pow(1 - cosine, 5);
    }
};

// A surface that glows: it gives off light and reflects none.
class diffuse_light : public material {
    public:
        explicit diffuse_light(const color& emit) : emit(emit) {}
        explicit diffuse_light(std::shared_ptr<texture> tex) : tex(std::move(tex)) {}

        std::optional<scatter_result> scatter(const ray& /*r_in*/,
                                              const hit_record& /*rec*/) const override {
            return std::nullopt;
        }

        color emitted(double u, double v, const point3& p) const override {
            return tex ? tex->value(u, v, p) : emit;
        }

    private:
        color emit;                    // used when there's no texture
        std::shared_ptr<texture> tex;  // nullptr for a plain colour
};
