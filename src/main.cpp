#include "color.h"

#include <iostream>

int main() {
    constexpr int image_width = 256;
    constexpr int image_height = 256;

    // PPM header: format, size, maximum color value
    std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";

    for (int j = 0; j < image_height; ++j) {
        std::clog << "\rScanlines remaining: " << ' ' << (image_height - j) << std::flush;
        for (int i = 0; i < image_width; ++i) {
            color pixel(double(i) / (image_width - 1), double(j) / (image_height - 1), 0.0);
            write_color(std::cout, pixel);
        }
    }

    std::clog << "\nDone.           \n";
}