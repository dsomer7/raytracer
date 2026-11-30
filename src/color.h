#pragma once

#include "interval.h"
#include "vec3.h"

#include <cmath>
#include <iostream>

using color = vec3;

// Light intensity -> the brightness value image files expect ("gamma 2")
inline double linear_to_double(double linear_component) {
    if (linear_component > 0) {
        return std::sqrt(linear_component);
    }
    return 0;
}

// One colour component in linear light -> a byte, 0..255, gamma-encoded.
inline int to_byte(double linear_component) {
    static constexpr interval intensity(0.000, 0.999);
    return static_cast<int>(256 * intensity.clamp(linear_to_double(linear_component)));
}

inline void write_color(std::ostream& out, const color& pixel) {
    out << to_byte(pixel.x) << ' ' << to_byte(pixel.y) << ' ' << to_byte(pixel.z) << '\n';
}
