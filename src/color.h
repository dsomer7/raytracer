#pragma once

#include "vec3.h"

#include <iostream>

using color = vec3;

inline void write_color(std::ostream& out, const color& pixel) {
    int r = static_cast<int>(255.999 * pixel.x);
    int g = static_cast<int>(255.999 * pixel.y);
    int b = static_cast<int>(255.999 * pixel.z);
    out << r << ' ' << g << ' ' << b << '\n';
}

