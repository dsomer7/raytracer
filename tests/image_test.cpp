#include "check.h"
#include "color.h"
#include "image.h"
#include "png_writer.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

int main() {
    // A 2×1 image: dark grey (linear 0.25, which gamma-encodes to 128), and too-bright red.
    image img;
    img.width = 2;
    img.height = 1;
    img.pixels = {color(0.25, 0.25, 0.25), color(5, 0, 0)};

    // Bytes: gamma-encoded and clamped, exactly like write_color.
    std::vector<std::uint8_t> bytes = to_rgb_bytes(img);
    CHECK(bytes == std::vector<std::uint8_t>({128, 128, 128, 255, 0, 0}));
    CHECK(to_byte(0.25) == 128 && to_byte(-1) == 0 && to_byte(9) == 255);

    // PPM text.
    std::ostringstream ppm;
    write_ppm(ppm, img);
    CHECK(ppm.str() == "P3\n2 1\n255\n128 128 128\n255 0 0\n");

    // PNG: a real file that starts with the 8-byte PNG signature.
    std::filesystem::path path = std::filesystem::temp_directory_path() / "raytracer_image_test.png";
    write_png(path.string(), img);
    std::ifstream file(path, std::ios::binary);
    std::string signature(8, '\0');
    file.read(signature.data(), 8);
    CHECK(file.good());
    CHECK(signature == std::string("\x89PNG\r\n\x1a\n", 8));
    file.close();
    std::filesystem::remove(path);

    // Writing to a folder that doesn't exist fails with an exception.
    bool failed = false;
    try {
        write_png("/no/such/folder/image.png", img);
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);

    return report("image_test");
}
