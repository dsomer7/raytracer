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

inline void write_color(std::ostream& out, const color& pixel) {
    double r_gamma = linear_to_double(pixel.x);
    double g_gamma = linear_to_double(pixel.y);
    double b_gamma = linear_to_double(pixel.z);
    
    // Map each component from [0, 1] to a byte, 0..255.
    static constexpr interval intensity(0.000, 0.999);
    int r = static_cast<int>(256 * intensity.clamp(r_gamma));
    int g = static_cast<int>(256 * intensity.clamp(g_gamma));
    int b = static_cast<int>(256 * intensity.clamp(b_gamma));
    out << r << ' ' << g << ' ' << b << '\n';
}

