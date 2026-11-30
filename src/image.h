#pragma once

#include "color.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

// An image held in memory, with colours in linear light (0..1).
struct image {
    int width = 0;
    int height = 0;
    std::vector<color> pixels;  // row by row, top row first

    // The pixel at column x, row y. Coordinates outside the image are clamped to the edge.
    color pixel(int x, int y) const {
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        return pixels[y * width + x];
    }
};

namespace ppm_detail {

// Reads the next number in a PPM header, skipping whitespace and # comments.
inline int read_header_number(std::istream& in) {
    while (true) {
        in >> std::ws;
        if (in.peek() == '#') {
            std::string comment;
            std::getline(in, comment);
        } else {
            break;
        }
    }
    int value = 0;
    if (!(in >> value)) {
        throw std::runtime_error("bad PPM header");
    }
    return value;
}

// Image files store gamma-encoded values; the renderer works in linear light.
// This undoes write_color's gamma 2: the square of the stored brightness.
inline double byte_to_linear(int value, int max_value) {
    double encoded = double(value) / max_value;
    return encoded * encoded;
}

}  // namespace ppm_detail

// Reads a PPM image: P3 (text) or P6 (binary), with up to 255 levels per channel.
inline image parse_ppm(std::istream& in) {
    std::string format;
    in >> format;
    if (format != "P3" && format != "P6") {
        throw std::runtime_error("not a P3 or P6 PPM file");
    }

    image img;
    img.width = ppm_detail::read_header_number(in);
    img.height = ppm_detail::read_header_number(in);
    int max_value = ppm_detail::read_header_number(in);
    if (img.width <= 0 || img.height <= 0 || max_value <= 0 || max_value > 255) {
        throw std::runtime_error("unsupported PPM size or maximum value");
    }
    in.get();  // the single whitespace character after the header

    img.pixels.resize(img.width * img.height);
    for (color& c : img.pixels) {
        int rgb[3];
        for (int& channel : rgb) {
            if (format == "P3") {
                in >> channel;
            } else {
                channel = in.get();  // one byte per channel
            }
        }
        if (!in) {
            throw std::runtime_error("PPM file ends too early");
        }
        c = color(ppm_detail::byte_to_linear(rgb[0], max_value),
                  ppm_detail::byte_to_linear(rgb[1], max_value),
                  ppm_detail::byte_to_linear(rgb[2], max_value));
    }
    return img;
}

inline image load_ppm(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("can't open " + path);
    }
    try {
        return parse_ppm(file);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(path + ": " + error.what());
    }
}

// The image as bytes, three per pixel (red, green, blue), gamma-encoded: what image files
// and screens expect.
inline std::vector<std::uint8_t> to_rgb_bytes(const image& img) {
    std::vector<std::uint8_t> bytes;
    bytes.reserve(img.pixels.size() * 3);
    for (const color& c : img.pixels) {
        bytes.push_back(std::uint8_t(to_byte(c.x)));
        bytes.push_back(std::uint8_t(to_byte(c.y)));
        bytes.push_back(std::uint8_t(to_byte(c.z)));
    }
    return bytes;
}

// Writes the image as a text PPM (P3).
inline void write_ppm(std::ostream& out, const image& img) {
    out << "P3\n" << img.width << ' ' << img.height << "\n255\n";
    for (const color& pixel : img.pixels) {
        write_color(out, pixel);
    }
}
