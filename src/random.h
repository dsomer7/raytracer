#pragma once

#include <random>

// A random double in [0, 1)
inline double random_double() {
    static std::mt19937 generator(12345);
    static std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(generator);
}

// A random double in [min, max)
inline double random_double(double min, double max) {
    return min + (max - min) * random_double();
}