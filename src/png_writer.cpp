#include "png_writer.h"

#include "image.h"

#include <stdexcept>
#include <string>

// The library's code is compiled here, and only here: in exactly one .cpp file.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

void write_png(const std::string& path, const image& img) {
    std::vector<std::uint8_t> bytes = to_rgb_bytes(img);
    int ok = stbi_write_png(path.c_str(), img.width, img.height, 3, bytes.data(), img.width * 3);
    if (!ok) {
        throw std::runtime_error("can't write " + path);
    }
}
