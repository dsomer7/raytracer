#pragma once

#include "color.h"
#include "hittable.h"
#include "image.h"
#include "interval.h"
#include "material.h"
#include "random.h"
#include "ray.h"
#include "vec3.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <mutex>
#include <numbers>
#include <optional>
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
        std::optional<color> background;    // colour of rays that hit nothing; empty: the sky

        // Called after each pass with the image so far and the samples per pixel done.
        // Return false to stop rendering early.
        using pass_callback = std::function<bool(const image&, int)>;

        // Renders the image. Without a callback, in one pass. With one, in passes of
        // samples_per_pass samples each, calling it after every pass: a progressive render.
        image render(const hittable& world, const pass_callback& on_pass = nullptr,
                     int samples_per_pass = 0) {
            initialize();

            int per_pass = (on_pass && samples_per_pass > 0) ? samples_per_pass : samples_per_pixel;
            std::vector<color> sum(image_width * image_height);  // all samples so far, added up
            int done = 0;

            for (int pass = 0; done < samples_per_pixel; ++pass) {
                int samples = std::min(per_pass, samples_per_pixel - done);
                render_pass(world, sum, samples, pass);
                done += samples;

                image current = average(sum, done);
                bool keep_going = !on_pass || on_pass(current, done);  // always report every pass
                if (done == samples_per_pixel || !keep_going) {
                    std::clog << "\rDone.                    \n";
                    return current;
                }
            }
            return average(sum, done);  // only reached if samples_per_pixel <= 0
        }

        // Renders and writes the image as a PPM, in one pass.
        void render(const hittable& world, std::ostream& out) { write_ppm(out, render(world)); }

    private:
        int image_height = 0;               // computed from image_width and aspect_ratio
        point3 center;                      // camera centr
        point3 pixel00_loc;                 // centre of pixel (0, 0) the top left one
        vec3 pixel_delta_u;                 // offset to the pixel to the right
        vec3 pixel_delta_v;                 // offset to the pixel below
        vec3 u, v, w;                       // camera frame: right, up, backwards (opposite the view direction)
        vec3 defocus_disk_u;                // the lens disk's horizontal radius
        vec3 defocus_disk_v;                // the lens disk's vertical radius

        void initialize() {
            image_height = std::max(1, int(image_width / aspect_ratio));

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

        // Adds `samples` more samples to every pixel's sum, on all threads.
        void render_pass(const hittable& world, std::vector<color>& sum, int samples, int pass) const {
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

                    // Seed by row and pass: the row's random numbers don't depend on which
                    // thread renders it, so the image is the same for any thread count.
                    seed_random(12345 + j + pass * 1000003);

                    for (int i = 0; i < image_width; ++i) {
                        color pixel_color(0, 0, 0);
                        for (int sample = 0; sample < samples; ++sample) {
                            ray r = get_ray(i, j);
                            pixel_color += ray_color(r, max_depth, world);
                        }
                        sum[j * image_width + i] += pixel_color;
                    }

                    std::lock_guard<std::mutex> lock(progress_mutex);
                    ++rows_done;
                    std::clog << "\rScanlines remaining: " << (image_height - rows_done) << ' '
                              << std::flush;
                }
            };

            std::vector<std::jthread> pool;
            for (int t = 0; t < thread_count(); ++t) {
                pool.emplace_back(worker);
            }
        }  // the jthreads are joined here, when pool is destroyed: the pass is done

        // The average of `samples` samples per pixel, as an image.
        image average(const std::vector<color>& sum, int samples) const {
            image img;
            img.width = image_width;
            img.height = image_height;
            img.pixels.resize(sum.size());
            double scale = 1.0 / samples;
            for (std::size_t k = 0; k < sum.size(); ++k) {
                img.pixels[k] = scale * sum[k];
            }
            return img;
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
            double x = random_double() - 0.5;  // one random number per statement (lesson 22)
            double y = random_double() - 0.5;
            return vec3(x, y, 0);
        }


    color ray_color(const ray& r, int depth, const hittable& world) const {
        // Bounced too often: assume no more light gets here
        if (depth <= 0) {
            return color(0, 0, 0);
        }

        if (auto rec = world.hit(r, interval(0.001, infinity))) {
            // Light the surface gives off itself, plus the light it reflects.
            color emission = rec->mat->emitted(rec->u, rec->v, rec->p);
            if (auto s = rec->mat->scatter(r, *rec)) {
                return emission + s->attenuation * ray_color(s->scattered, depth - 1, world);
            }
            return emission;
        }

        // The ray escaped: it sees the background.
        if (background) {
            return *background;
        }

        vec3 unit_direction = unit_vector(r.direction());
        double a = 0.5 * (unit_direction.y + 1.0);
        return (1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0);
    }
};
