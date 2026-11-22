#pragma once

#include "color.h"
#include "hittable.h"
#include "interval.h"
#include "ray.h"
#include "vec3.h"

#include <algorithm>
#include <iostream>

class camera {
    public:
        double aspect_ratio = 1.0; // image width divided by height
        int image_width = 100;       // in pixels

        void render(const hittable& world, std::ostream& out) {
            initialize();

            out << "P3\n" << image_width << ' ' << image_height << "\n255\n";

            for (int j = 0; j < image_height; ++j) {
                std::clog << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
                for (int i = 0; i < image_width; ++i) {
                    point3 pixel_center = pixel00_loc + (i * pixel_delta_u) + (j * pixel_delta_v);
                    vec3 ray_direction = pixel_center - center;
                    ray r(center, ray_direction);

                    write_color(out, ray_color(r, world));
                }
            }

            std::clog << "\nDone.                   \n";
        }

    private:
        int image_height = 0;      // computed from image_width and aspect_ratio
        point3 center;             // camera centr
        point3 pixel00_loc;        // centre of pixel (0, 0) the top left one
        vec3 pixel_delta_u;        // offset to the pixel to the right
        vec3 pixel_delta_v;        // offset to the pixel below

        void initialize() {
            image_height = std::max(1, int(image_width / aspect_ratio));
            
            // Viewport dimentions
            double focal_length = 1.0;
            double viewport_height = 2.0;
            double viewport_width = viewport_height * (double (image_width) / image_height);
            
            center = point3(0, 0, 0);

            // Vectors along the viewport's edges: u goes right, v goes down.
            vec3 viewport_u(viewport_width, 0, 0);
            vec3 viewport_v(0, -viewport_height, 0);

            // Distance from one pixel centre to the next.
            pixel_delta_u = viewport_u / image_width;
            pixel_delta_v = viewport_v / image_height;

            // Where the top-left pixel's centre is.
            point3 viewport_upper_left = center - vec3(0, 0, focal_length) - viewport_u / 2 - viewport_v / 2;
            pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
        }

    color ray_color(const ray& r, const hittable& world) {
        if (auto rec = world.hit(r, interval(0, infinity))) {
            return 0.5 * (rec->normal + color(1, 1, 1));
        }

        vec3 unit_direction = unit_vector(r.direction());
        double a = 0.5 * (unit_direction.y + 1.0);
        return (1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0);
    }
};
