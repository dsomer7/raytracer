#include "camera.h"
#include "check.h"
#include "hittable_list.h"
#include "material.h"
#include "sphere.h"

#include <memory>
#include <sstream>
#include <string>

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

    return report("camera_test");
}