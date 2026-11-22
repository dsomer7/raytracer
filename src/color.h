#pragma once

#include "interval.h"
#include "vec3.h"

#include <iostream>

using color = vec3;

inline void write_color(std::ostream& out, const color& pixel) {
    // Map each component from [0, 1] to a byte, 0..255.
    static constexpr interval intensity(0.000, 0.999);
    int r = static_cast<int>(256 * intensity.clamp(pixel.x));
    int g = static_cast<int>(256 * intensity.clamp(pixel.y));
    int b = static_cast<int>(256 * intensity.clamp(pixel.z));
    out << r << ' ' << g << ' ' << b << '\n';
}

