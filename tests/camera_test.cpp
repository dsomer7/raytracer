#include "camera.h"
#include "check.h"
#include "hittable_list.h"
#include "image.h"
#include "material.h"
#include "sphere.h"

#include <memory>
#include <sstream>
#include <string>
#include <vector>

int main() {
    // Render a tiny image of an empty world into a string instead of a file.
    hittable_list world;
    camera cam;
    cam.aspect_ratio = 2.0;
    cam.image_width = 4;

    std::ostringstream out;
    cam.render(world, out);

    // The header must have the right size: 4 wide, 4 / 2.0 = 2 tall.
    std::istringstream in(out.str());
    std::string format;
    int width = 0, height = 0, max_value = 0;
    in >> format >> width >> height >> max_value;
    CHECK(format == "P3");
    CHECK(width == 4);
    CHECK(height == 2);
    CHECK(max_value == 255);

    // Then exactly width * height pixels, three numbers each, all in 0..255.
    int pixels = 0;
    int r = 0, g = 0, b = 0;
    while (in >> r >> g >> b) {
        CHECK(0 <= r && r <= 255 && 0 <= g && g <= 255 && 0 <= b && b <= 255);
        ++pixels;
    }
    CHECK(pixels == width * height);

    // An empty world is all sky. The top-left pixel is a blend towards
    // sky blue (0.5, 0.7, 1.0): full blue, but less than full red.
    std::istringstream first(out.str());
    first >> format >> width >> height >> max_value >> r >> g >> b;
    CHECK(r < 255 && b == 255);

    // The image must not depend on the number of threads.
    hittable_list scene;
    scene.add(std::make_shared<sphere>(point3(0, 0, -1), 0.5,
                                       std::make_shared<lambertian>(color(0.5, 0.5, 0.5))));
    camera multi;
    multi.image_width = 16;
    multi.samples_per_pixel = 4;
    std::ostringstream one_thread, many_threads;
    multi.threads = 1;
    multi.render(scene, one_thread);
    multi.threads = 4;
    multi.render(scene, many_threads);
    CHECK(one_thread.str() == many_threads.str());

    // Inside a glowing sphere, with a black background: every ray hits the sphere's inside,
    // which gives off 0.5 and reflects nothing. 0.5 in linear light is sqrt(0.5) = 0.707
    // after gamma, which is 181 in the file — for every pixel, whatever the random numbers.
    hittable_list glowing;
    glowing.add(std::make_shared<sphere>(point3(0, 0, 0), 10.0,
                                         std::make_shared<diffuse_light>(color(0.5, 0.5, 0.5))));
    camera inside;
    inside.image_width = 8;
    inside.samples_per_pixel = 3;
    inside.background = color(0, 0, 0);
    std::ostringstream lit;
    inside.render(glowing, lit);
    std::istringstream lit_in(lit.str());
    lit_in >> format >> width >> height >> max_value;
    bool all_181 = true;
    while (lit_in >> r >> g >> b) {
        all_181 = all_181 && r == 181 && g == 181 && b == 181;
    }
    CHECK(all_181);

    // With a background and nothing to hit, the image is the background.
    camera dark;
    dark.image_width = 4;
    dark.background = color(0, 0, 0);
    std::ostringstream empty_image;
    dark.render(world, empty_image);
    CHECK(empty_image.str().find("P3\n4 4\n255\n0 0 0\n") == 0);

    // Progressive rendering: 6 samples in passes of 2 calls back three times.
    camera progressive;
    progressive.image_width = 8;
    progressive.samples_per_pixel = 6;
    std::vector<int> reported;
    image result = progressive.render(
        scene, [&](const image&, int samples) { reported.push_back(samples); return true; }, 2);
    CHECK(reported == std::vector<int>({2, 4, 6}));
    CHECK(result.width == 8 && result.height == 8);

    // Returning false stops after that pass.
    int calls = 0;
    progressive.render(scene, [&](const image&, int) { ++calls; return false; }, 2);
    CHECK(calls == 1);

    // Without a callback it's one pass: the same image as the PPM-writing render.
    std::ostringstream as_ppm, from_image;
    progressive.render(scene, as_ppm);
    write_ppm(from_image, progressive.render(scene));
    CHECK(as_ppm.str() == from_image.str());

    return report("camera_test");
}