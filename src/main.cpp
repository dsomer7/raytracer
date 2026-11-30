#include "bvh.h"
#include "camera.h"
#include "color.h"
#include "hittable_list.h"
#include "material.h"
#include "random.h"
#include "sphere.h"
#include "vec3.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

// Four spheres, seen from above and to the left, with depth of field.
void render_three_spheres(int threads, std::ostream& out) {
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
    cam.threads = threads;

    cam.vfov = 20;
    cam.lookfrom = point3(-2, 2, 1);
    cam.lookat = point3(0, 0, -1);
    cam.vup = vec3(0, 1, 0);

    cam.defocus_angle = 10.0;
    cam.focus_dist = 3.4;

    cam.render(world, out);
}

// A field of random small spheres around three big ones.
void render_final_scene(int image_width, int samples_per_pixel, int threads, std::ostream& out) {
    hittable_list world;

    auto ground_material = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    // The ground is kept out of the BVH: its huge box would cover the whole tree.
    auto ground = std::make_shared<sphere>(point3(0, -1000, 0), 1000, ground_material);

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

    std::clog << "Scene: " << world.objects.size() + 1 << " spheres\n";  // + 1: the ground

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = image_width;
    cam.samples_per_pixel = samples_per_pixel;
    cam.max_depth = 50;
    cam.threads = threads;

    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);

    cam.defocus_angle = 0.6;
    cam.focus_dist = 10.0;

    // The spheres go into a BVH; the scene is the ground plus that tree.
    hittable_list scene;
    scene.add(ground);
    scene.add(std::make_shared<bvh_node>(world));
    cam.render(scene, out);
}

// Renders the final-scene preview several times and reports the fastest and the median time
// Every run starts from the same seed, so every run does exactly the same work
void run_benchmark(int threads, int runs) {
    std::vector<double> seconds;
    std::string first_image;
    bool all_identical = true;

    for (int run = 0; run < runs; ++run) {
        seed_random(12345);
        std::ostringstream image;

        auto start = std::chrono::steady_clock::now();
        render_final_scene(400, 10, threads, image);
        std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;

        seconds.push_back(elapsed.count());
        std::clog << "Run " << (run + 1) << ": " << elapsed.count() << " s\n";

        if (run == 0) {
            first_image = image.str();
        } else if (image.str() != first_image) {
            all_identical = false;
        }
    }

    std::sort(seconds.begin(), seconds.end());
    std::clog << "Fastest: " << seconds.front() << "s, median: " << seconds[seconds.size() / 2] << " s\n";
    std::clog << (all_identical ? "All runs produced identical images.\n" : "WARNING: runs produced different images!\n");
}

int main(int argc, char* argv[]) {
    // Which scene? The first command-line argument decides; no argument means the default.
    std::string scene = argc > 1 ? argv[1] : "final-preview";
    // How many threads? The second argument; no argument (or 0) means all hardware threads
    int threads = argc > 2 ? std::stoi(argv[2]) : 0;

    auto start = std::chrono::steady_clock::now();

    if (scene == "three-spheres") {
        render_three_spheres(threads, std::cout);
    } else if (scene == "final-preview") {
        render_final_scene(400, 10, threads, std::cout);
    } else if (scene == "final") {
        render_final_scene(1200, 100, threads, std::cout);
    } else if (scene == "bench") {
        run_benchmark(threads, 5);
        return 0;
    } else {
        std::cerr << "Unknown scene: " << scene << '\n'
                  << "Usage: raytracer [three-spheres | final-preview | final | bench] [threads]\n";
        return 1;
    }

    std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
    std::clog << "Render time: " << elapsed.count() << " s\n";
}