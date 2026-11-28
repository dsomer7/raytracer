#pragma once

#include "color.h"
#include "hittable.h"
#include "interval.h"
#include "material.h"
#include "random.h"
#include "ray.h"
#include "vec3.h"

#include <algorithm>
#include <iostream>

class camera {
    public:
        double aspect_ratio = 1.0;      // image width divided by height
        int image_width = 100;          // in pixels
        int samples_per_pixel = 10;     // random samples averaged for each pixel
        int max_depth = 10;             // maximum bumber of bounces per ray

        void render(const hittable& world, std::ostream& out) {
            initialize();

            out << "P3\n" << image_width << ' ' << image_height << "\n255\n";

            for (int j = 0; j < image_height; ++j) {
                std::clog << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
                for (int i = 0; i < image_width; ++i) {
                    color pixel_color(0, 0, 0);
                    for (int sample = 0; sample < samples_per_pixel; ++sample) {
                        ray r = get_ray(i, j);
                        pixel_color += ray_color(r, max_depth, world);
                    }
                    write_color(out, pixel_samples_scale * pixel_color);
                }
            }

            std::clog << "\nDone.                   \n";
        }

    private:
        int image_height = 0;               // computed from image_width and aspect_ratio
        double pixel_samples_scale = 1.0;   // 1 / samples per pixel: turns a sum into an average
        point3 center;                      // camera centr
        point3 pixel00_loc;                 // centre of pixel (0, 0) the top left one
        vec3 pixel_delta_u;                 // offset to the pixel to the right
        vec3 pixel_delta_v;                 // offset to the pixel below

        void initialize() {
            image_height = std::max(1, int(image_width / aspect_ratio));

            pixel_samples_scale = 1.0 / samples_per_pixel;
            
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

        // A ray from the camera centre through a random point inside pixel (i, j)
        ray get_ray(int i, int j) const {
            vec3 offset = sample_square();
            point3 pixel_sample = pixel00_loc + ((i + offset.x) * pixel_delta_u) + ((j + offset.y) * pixel_delta_v);
            return ray(center, pixel_sample - center);
        }

        // A random point in the square from (-0.5, -0.5) to (0.5, 0.5)
        static vec3 sample_square() {
            return vec3(random_double() - 0.5, random_double() - 0.5, 0);
        }


    color ray_color(const ray& r, int depth, const hittable& world) {
        // Bounced too often: assume no more light gets here
        if (depth <= 0) {
            return color(0, 0, 0);
        }

        if (auto rec = world.hit(r, interval(0.001, infinity))) {
            if (auto s = rec->mat->scatter(r, *rec)) {
                return s ->attenuation * ray_color(s->scattered, depth - 1, world);
            }
            return color(0, 0, 0);
        }

        vec3 unit_direction = unit_vector(r.direction());
        double a = 0.5 * (unit_direction.y + 1.0);
        return (1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0);
    }
};
