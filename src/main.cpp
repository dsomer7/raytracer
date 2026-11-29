#include "camera.h"
#include "color.h"
#include "hittable_list.h"
#include "material.h"
#include "random.h"
#include "sphere.h"
#include "vec3.h"

#include <iostream>
#include <memory>
#include <string>

// Four spheres, seen from above and to the left, with depth of field.
void render_three_spheres() {
    auto material_ground = std::make_shared<lambertian>(color(0.8, 0.8, 0.0));
    auto material_center = std::make_shared<lambertian>(color(0.1, 0.2, 0.5));
    auto material_left = std::make_shared<dielectric>(1.50);
    auto material_bubble = std::make_shared<dielectric>(1.00 / 1.50);
    auto material_right = std::make_shared<metal>(color(0.8, 0.6, 0.2), 1.0);

    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0.0, -100.5, -1.0), 100.0, material_ground));
    world.add(std::make_shared<sphere>(point3(0.0, 0.0, -1.2), 0.5, material_center));
    world.add(std::make_shared<sphere>(point3(-1.0, 0.0, -1.0), 0.5, material_left));
    world.add(std::make_shared<sphere>(point3(-1.0, 0.0, -1.0), 0.4, material_bubble));
    world.add(std::make_shared<sphere>(point3(1.0, 0.0, -1.0), 0.5, material_right));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 100;
    cam.max_depth = 50;

    cam.vfov = 20;
    cam.lookfrom = point3(-2, 2, 1);
    cam.lookat = point3(0, 0, -1);
    cam.vup = vec3(0, 1, 0);

    cam.defocus_angle = 10.0;
    cam.focus_dist = 3.4;

    cam.render(world, std::cout);
}

// A field of random small spheres around three big ones.
void render_final_scene(int image_width, int samples_per_pixel) {
    hittable_list world;

    auto ground_material = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, ground_material));

    for (int a = -11; a < 11; ++a) {
        for (int b = -11; b < 11; ++b) {
            double choose_mat = random_double();
            point3 center(a + 0.9 * random_double(), 0.2, b + 0.9 * random_double());

            // Keep a gap around the big metal sphere.
            if ((center - point3(4, 0.2, 0)).length() <= 0.9) {
                continue;
            }

            if (choose_mat < 0.8) {
                // matte, 80% of the spheres
                color albedo = random_vec3(0, 1) * random_vec3(0, 1);
                world.add(std::make_shared<sphere>(center, 0.2,
                                                   std::make_shared<lambertian>(albedo)));
            } else if (choose_mat < 0.95) {
                // metal, 15%
                color albedo = random_vec3(0.5, 1);
                double fuzz = random_double(0, 0.5);
                world.add(std::make_shared<sphere>(center, 0.2,
                                                   std::make_shared<metal>(albedo, fuzz)));
            } else {
                // glass, 5%
                world.add(std::make_shared<sphere>(center, 0.2,
                                                   std::make_shared<dielectric>(1.5)));
            }
        }
    }

    world.add(std::make_shared<sphere>(point3(0, 1, 0), 1.0, std::make_shared<dielectric>(1.5)));
    world.add(std::make_shared<sphere>(point3(-4, 1, 0), 1.0,
                                       std::make_shared<lambertian>(color(0.4, 0.2, 0.1))));
    world.add(std::make_shared<sphere>(point3(4, 1, 0), 1.0,
                                       std::make_shared<metal>(color(0.7, 0.6, 0.5), 0.0)));

    std::clog << "Scene: " << world.objects.size() << " spheres\n";

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = image_width;
    cam.samples_per_pixel = samples_per_pixel;
    cam.max_depth = 50;

    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);

    cam.defocus_angle = 0.6;
    cam.focus_dist = 10.0;

    cam.render(world, std::cout);
}

int main(int argc, char* argv[]) {
    // Which scene? The first command-line argument decides; no argument means the default.
    std::string scene = argc > 1 ? argv[1] : "final-preview";

    if (scene == "three-spheres") {
        render_three_spheres();
    } else if (scene == "final-preview") {
        render_final_scene(400, 10);
    } else if (scene == "final") {
        render_final_scene(1200, 100);
    } else {
        std::cerr << "Unknown scene: " << scene << '\n'
                  << "Usage: raytracer [three-spheres | final-preview | final]\n";
        return 1;
    }
}