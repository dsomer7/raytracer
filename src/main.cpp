#include "color.h"
#include "vec3.h"
#include "ray.h"
#include "sphere.h"
#include "hittable_list.h"
#include "hittable.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <memory>

constexpr double infinity = std::numeric_limits<double>::infinity();

color ray_color(const ray& r, const hittable& world) {
    if (auto rec = world.hit(r, 0, infinity)) {
        return 0.5 * (rec->normal + color(1, 1, 1));
    }

    vec3 unit_direction = unit_vector(r.direction());
    double a = 0.5 * (unit_direction.y + 1.0);
    return (1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0);
}


int main() {
    // Image
    constexpr double aspect_ratio = 16.0 / 9.0;
    constexpr int image_width = 400;
    constexpr int image_height = std::max(1, int(image_width / aspect_ratio));

    // World
    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0, 0, -1), 0.5));
    world.add(std::make_shared<sphere>(point3(0, -100.5, -1), 100));

    // Camera
    constexpr double focal_length = 1.0;
    constexpr double viewport_height = 2.0;
    constexpr double viewport_width = viewport_height * (double (image_width) / image_height);
    constexpr point3 camera_center(0, 0, 0);

    // Vectors along the viewport's edges: u goes right, v goes down.
    constexpr vec3 viewport_u(viewport_width, 0, 0);
    constexpr vec3 viewport_v(0, -viewport_height, 0);

    // Distance from one pixel centre to the next.
    constexpr vec3 pixel_delta_u = viewport_u / image_width;
    constexpr vec3 pixel_delta_v = viewport_v / image_height;

    // Where the top-left pixel's centre is.
    constexpr point3 viewport_upper_left = camera_center - vec3(0, 0, focal_length) - viewport_u / 2 - viewport_v / 2;
    constexpr point3 pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

    // Render
    std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";

    for (int j = 0; j < image_height; ++j) {
        std::clog << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
        for (int i = 0; i < image_width; ++i) {
            point3 pixel_center = pixel00_loc + i * pixel_delta_u + j * pixel_delta_v;
            vec3 ray_direction = pixel_center - camera_center;
            ray r(camera_center, ray_direction);
            
            write_color(std::cout, ray_color(r, world));
        }
    }

    std::clog << "\rDone.               \n";
}