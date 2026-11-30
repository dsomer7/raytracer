// Reference-image tests: render small versions of the scenes and compare them with
// images saved in tests/reference/. Run with --update to save new reference images.

#include "builtin_scenes.h"
#include "check.h"
#include "image.h"
#include "random.h"
#include "scene.h"
#include "scene_file.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// RT_SOURCE_DIR is defined by CMakeLists.txt: the project's root folder.
static const fs::path source_dir = RT_SOURCE_DIR;
static const fs::path reference_dir = source_dir / "tests" / "reference";

struct reference_case {
    std::string name;
    std::function<scene()> make_scene;
    int width;
    int samples_per_pixel;
};

// Reads the bytes of a text PPM (P3) written by write_ppm. Empty if the file doesn't exist.
static std::vector<int> read_ppm_values(const fs::path& path, int& width, int& height) {
    std::ifstream file(path);
    std::string format;
    int max_value = 0;
    if (!(file >> format >> width >> height >> max_value) || format != "P3") {
        return {};
    }
    std::vector<int> values(std::size_t(width) * height * 3);
    for (int& v : values) {
        file >> v;
    }
    return file ? values : std::vector<int>{};
}

// How different two images are: the average difference per channel (0..255), and the
// share of pixels where some channel differs by more than 32 levels.
struct image_difference {
    double mean_abs = 0;
    double share_large = 0;
};

static image_difference compare(const std::vector<int>& a, const std::vector<int>& b) {
    image_difference d;
    std::size_t large = 0;
    double total = 0;
    for (std::size_t k = 0; k < a.size(); k += 3) {
        int worst = 0;
        for (std::size_t c = 0; c < 3; ++c) {
            int diff = std::abs(a[k + c] - b[k + c]);
            total += diff;
            worst = std::max(worst, diff);
        }
        if (worst > 32) {
            ++large;
        }
    }
    d.mean_abs = total / double(a.size());
    d.share_large = double(large) / double(a.size() / 3);
    return d;
}

// Saves the rendered image and a difference image (differences x 4) for a failed case.
static void save_failure(const std::string& name, const image& actual, const std::vector<int>& expected) {
    fs::create_directories("reference_failures");
    {
        std::ofstream out(fs::path("reference_failures") / (name + "_actual.ppm"));
        write_ppm(out, actual);
    }
    std::vector<std::uint8_t> bytes = to_rgb_bytes(actual);
    std::ofstream diff(fs::path("reference_failures") / (name + "_diff.ppm"));
    diff << "P3\n" << actual.width << ' ' << actual.height << "\n255\n";
    for (std::size_t k = 0; k < bytes.size(); ++k) {
        diff << std::min(255, 4 * std::abs(int(bytes[k]) - expected[k])) << (k % 3 == 2 ? '\n' : ' ');
    }
}

int main(int argc, char* argv[]) {
    bool update = argc > 1 && std::string(argv[1]) == "--update";

    auto from_file = [](const char* file) {
        return [file] { return load_scene((source_dir / "scenes" / file).string()); };
    };
    const std::vector<reference_case> cases = {
        {"three-spheres", from_file("three-spheres.json"), 160, 16},
        {"triangles", from_file("triangles.json"), 160, 16},
        {"cornell-box", from_file("cornell-box.json"), 100, 32},
        {"checker-night", from_file("checker-night.json"), 160, 32},
        {"final", [] { return final_scene(160, 8); }, 160, 8},
    };

    for (const reference_case& c : cases) {
        seed_random(12345);  // the same scene every time (the final scene is random)
        scene s = c.make_scene();
        s.cam.image_width = c.width;
        s.cam.samples_per_pixel = c.samples_per_pixel;
        image actual = s.cam.render(s.world);

        fs::path reference_file = reference_dir / (c.name + ".ppm");
        if (update) {
            fs::create_directories(reference_dir);
            std::ofstream out(reference_file);
            write_ppm(out, actual);
            std::cout << "updated " << reference_file.string() << '\n';
            continue;
        }

        int width = 0, height = 0;
        std::vector<int> expected = read_ppm_values(reference_file, width, height);
        if (expected.empty()) {
            std::cerr << c.name << ": no reference image (run reference_test --update)\n";
            ++failures;
            continue;
        }
        if (width != actual.width || height != actual.height) {
            std::cerr << c.name << ": size differs from the reference\n";
            ++failures;
            continue;
        }

        std::vector<std::uint8_t> bytes = to_rgb_bytes(actual);
        std::vector<int> values(bytes.begin(), bytes.end());
        image_difference d = compare(values, expected);
        std::cout << c.name << ": mean difference " << d.mean_abs << ", large differences in "
                  << 100 * d.share_large << "% of pixels\n";

        // Tolerances: a different compiler or maths library may change a few results in the
        // last bits, which can send a few random paths elsewhere. A real change to the
        // renderer changes far more.
        bool ok = d.mean_abs <= 1.0 && d.share_large <= 0.005;
        CHECK(ok);
        if (!ok) {
            save_failure(c.name, actual, expected);
            std::cerr << c.name << ": differs from the reference; see reference_failures/\n";
        }
    }

    return update ? 0 : report("reference_test");
}
