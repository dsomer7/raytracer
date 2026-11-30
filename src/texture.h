#pragma once

#include "color.h"
#include "image.h"
#include "interval.h"
#include "vec3.h"

#include <cmath>
#include <utility>

// A colour that can vary over a surface.
class texture {
    public:
        virtual ~texture() = default;

        // The colour at texture coordinates (u, v), at point p.
        virtual color value(double u, double v, const point3& p) const = 0;
};

// The same colour everywhere.
class solid_color final : public texture {
    public:
        explicit solid_color(const color& albedo) : albedo(albedo) {}

        color value(double /*u*/, double /*v*/, const point3& /*p*/) const override { return albedo; }

    private:
        color albedo;
};

// A 3D checkerboard of cubes of size `scale`, alternating between two colours.
class checker_texture final : public texture {
    public:
        checker_texture(double scale, const color& even, const color& odd)
            : inverse_scale(1.0 / scale), even(even), odd(odd) {}

        color value(double /*u*/, double /*v*/, const point3& p) const override {
            // The cell walls are shifted by a billionth: a surface lying exactly on a wall
            // (a floor at y = 0) would otherwise flip between cells with rounding errors.
            constexpr double shift = 1e-9;
            int x = int(std::floor(inverse_scale * p.x + shift));
            int y = int(std::floor(inverse_scale * p.y + shift));
            int z = int(std::floor(inverse_scale * p.z + shift));
            bool is_even = (x + y + z) % 2 == 0;
            return is_even ? even : odd;
        }

    private:
        double inverse_scale;
        color even;
        color odd;
};

// An image wrapped onto the surface using its texture coordinates:
// u goes left to right across the image, v from bottom to top.
class image_texture final : public texture {
    public:
        explicit image_texture(image img) : img(std::move(img)) {}

        color value(double u, double v, const point3& /*p*/) const override {
            // Clamp to [0, 1], and flip v: image rows go top to bottom.
            u = interval(0, 1).clamp(u);
            v = 1.0 - interval(0, 1).clamp(v);

            int x = int(u * img.width);
            int y = int(v * img.height);
            return img.pixel(x, y);  // pixel() keeps x = width (u = 1) inside the image
        }

    private:
        image img;
};
