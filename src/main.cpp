#include "builtin_scenes.h"
#include "camera.h"
#include "cli.h"
#include "image.h"
#include "png_writer.h"
#include "random.h"
#include "scene.h"
#include "scene_file.h"

#ifdef RT_HAVE_PREVIEW
#include "preview.h"  // only when the preview window is available (CMakeLists.txt)
#endif

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// Renders the final-scene preview several times and reports the fastest and the median time.
// Every run starts from the same seed, so every run does exactly the same work.
void run_benchmark(int runs, int threads) {
    std::vector<double> seconds;
    std::string first_image;
    bool all_identical = true;

    for (int run = 0; run < runs; ++run) {
        seed_random(12345);
        std::ostringstream image;

        auto start = std::chrono::steady_clock::now();
        scene s = final_scene(400, 10);
        s.cam.threads = threads;
        s.cam.render(s.world, image);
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
    std::clog << "Fastest: " << seconds.front() << " s, median: " << seconds[seconds.size() / 2]
              << " s\n";
    std::clog << (all_identical ? "All runs produced identical images.\n"
                                : "WARNING: runs produced different images!\n");
}

// A scene file, or one of the built-in scenes.
scene load_any_scene(const std::string& name) {
    if (name.ends_with(".json")) {
        return load_scene(name);
    }
    if (name == "final-preview") {
        return final_scene(400, 10);
    }
    if (name == "final") {
        return final_scene(1200, 100);
    }
    throw std::runtime_error("unknown scene \"" + name + "\" (try --help)");
}

// Writes the image to the output file (PNG or PPM, by its extension), or to standard output.
void save_image(const image& img, const std::string& output) {
    if (output.empty()) {
        write_ppm(std::cout, img);
    } else if (output.ends_with(".png")) {
        write_png(output, img);
    } else {
        std::ofstream file(output);
        if (!file) {
            throw std::runtime_error("can't write " + output);
        }
        write_ppm(file, img);
    }
}

int run(const options& opts) {
    if (opts.help) {
        std::cout << usage_text;
        return 0;
    }
    if (opts.scene == "bench") {
        run_benchmark(5, opts.threads);
        return 0;
    }

    auto start = std::chrono::steady_clock::now();

    scene s = load_any_scene(opts.scene);
    if (opts.samples_per_pixel > 0) {
        s.cam.samples_per_pixel = opts.samples_per_pixel;
    }
    if (opts.width > 0) {
        s.cam.image_width = opts.width;
    }
    s.cam.threads = opts.threads;

    auto report = [&](const image& img) {
        std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
        std::clog << "Render time: " << elapsed.count() << " s\n";
        save_image(img, opts.output);
    };

    if (opts.preview) {
#ifdef RT_HAVE_PREVIEW
        // Passes of about a twentieth of the samples (at least one): frequent updates,
        // without spending much time on them.
        int samples_per_pass = std::max(1, s.cam.samples_per_pixel / 20);
        render_with_preview(s.cam, s.world, samples_per_pass, report);
#else
        throw std::runtime_error("this build has no preview window (SDL3 wasn't found)");
#endif
    } else {
        report(s.cam.render(s.world));
    }
    return 0;
}

int main(int argc, char* argv[]) {
    try {
        std::vector<std::string> args(argv + 1, argv + argc);
        return run(parse_args(args));
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
