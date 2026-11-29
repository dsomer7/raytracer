#pragma once

#include "color.h"
#include "hittable.h"
#include "interval.h"
#include "material.h"
#include "random.h"
#include "ray.h"
#include "vec3.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <mutex>
#include <numbers>
#include <thread>
#include <vector>

class camera {
    public:
        double aspect_ratio = 1.0;          // image width divided by height
        int image_width = 100;              // in pixels
        int samples_per_pixel = 10;         // random samples averaged for each pixel
        int max_depth = 10;                 // maximum bumber of bounces per ray
        double vfov = 90;                   // vertical field of view, in degrees
        point3 lookfrom  = point3(0, 0, 0); // where the camera is
        point3 lookat = point3(0, 0, -1);   // the point it looks at
        vec3 vup = vec3(0, 1, 0);           // which way is "up" for the camera
        double defocus_angle = 0;           // how wide the cone of rays through each pixel is, in degrees
        double focus_dist = 10;             // distance from lookfrom to the plane that's perfectly sharp
        int threads = 0;                    // threads to render with; 0 means one per hardware thread

        void render(const hittable& world, std::ostream& out) {
            initialize();

            // Every thread writes its pixels here; the file is written at the end.
            std::vector<color> framebuffer(image_width * image_height);

            std::atomic<int> next_row = 0;   // the next row nobody has started yet
            int rows_done = 0;               // protected by progress_mutex
            std::mutex progress_mutex;

            // What each thread does: take the next free row, render it, repeat.
            auto worker = [&]() {
                while (true) {
                    int j = next_row++;
                    if (j >= image_height) {
                        return;
                    }

                    // Seed by row: the row's random numbers don't depend on which
                    // thread renders it, so the image is the same for any thread count.
                    seed_random(12345 + j);

                    for (int i = 0; i < image_width; ++i) {
                        color pixel_color(0, 0, 0);
                        for (int sample = 0; sample < samples_per_pixel; ++sample) {
                            ray r = get_ray(i, j);
                            pixel_color += ray_color(r, max_depth, world);
                        }
                        framebuffer[j * image_width + i] = pixel_samples_scale * pixel_color;
                    }

                    std::lock_guard<std::mutex> lock(progress_mutex);
                    ++rows_done;
                    std::clog << "\rScanlines remaining: " << (image_height - rows_done) << ' '
                              << std::flush;
                }
            };

            {
                std::vector<std::jthread> pool;
                for (int t = 0; t < thread_count(); ++t) {
                    pool.emplace_back(worker);
                }
            }  // the jthreads are joined here: all rows are done

            out << "P3\n" << image_width << ' ' << image_height << "\n255\n";
            for (const color& pixel : framebuffer) {
                write_color(out, pixel);
            }

            std::clog << "\rDone.                    \n";
        }

    private:
        int image_height = 0;               // computed from image_width and aspect_ratio
        double pixel_samples_scale = 1.0;   // 1 / samples per pixel: turns a sum into an average
        point3 center;                      // camera centr
        point3 pixel00_loc;                 // centre of pixel (0, 0) the top left one
        vec3 pixel_delta_u;                 // offset to the pixel to the right
        vec3 pixel_delta_v;                 // offset to the pixel below
        vec3 u, v, w;                       // camera frame: right, up, backwards (opposite the view direction)
        vec3 defocus_disk_u;                // the lens disk's horizontal radius
        vec3 defocus_disk_v;                // the lens disk's vertical radius

        void initialize() {
            image_height = std::max(1, int(image_width / aspect_ratio));

            pixel_samples_scale = 1.0 / samples_per_pixel;
            
            center = lookfrom;

            // Viewport dimensions, from the field of view
            // The viewport sits on the focus plane, where everything is sharp
            double theta = degrees_to_radians(vfov);
            double h = std::tan(theta / 2);
            double viewport_height = 2 * h * focus_dist;
            double viewport_width = viewport_height * (double(image_width) / image_height);

            // The camera's own coordinate frame: three perpendicular unit vectors
            w = unit_vector(lookfrom - lookat);
            u = unit_vector(cross(vup, w));
            v = cross(w, u);

            // Vectors along the viewport's edges: viewport_u goes right, viewport_v goes down
            vec3 viewport_u = viewport_width * u;
            vec3 viewport_v = viewport_height * -v;

            // Distance from one pixel centre to the next.
            pixel_delta_u = viewport_u / image_width;
            pixel_delta_v = viewport_v / image_height;

            // Where the top-left pixel's centre is.
            point3 viewport_upper_left = center - (focus_dist * w) - viewport_u / 2 - viewport_v / 2;
            pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

            // The lens: a disk around the camera centre, sized by the defocus angle
            double defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
            defocus_disk_u = u * defocus_radius;
            defocus_disk_v = v * defocus_radius;
        }

        int thread_count() const {
            if (threads > 0) {
                return threads;
            }
            return std::max(1, int(std::thread::hardware_concurrency()));
        }

        static double degrees_to_radians(double degrees) {
            return degrees * std::numbers::pi / 180.0;
        }

        // A ray from a random point on the lens through a random point inside pixel (i, j)
        ray get_ray(int i, int j) const {
            vec3 offset = sample_square();
            point3 pixel_sample = pixel00_loc + ((i + offset.x) * pixel_delta_u) + ((j + offset.y) * pixel_delta_v);
            point3 ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
            return ray(ray_origin, pixel_sample - ray_origin);
        }

        // A random point on the lens disk
        point3 defocus_disk_sample() const {
            vec3 p = random_in_unit_disk();
            return center + (p.x * defocus_disk_u) + (p.y * defocus_disk_v);
        }

        // A random point in the square from (-0.5, -0.5) to (0.5, 0.5)
        static vec3 sample_square() {
            return vec3(random_double() - 0.5, random_double() - 0.5, 0);
        }


    color ray_color(const ray& r, int depth, const hittable& world) const {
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
