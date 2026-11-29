#pragma once

#include "vec3.h"

#include <cmath>
#include <random>

// Each thread has its own random number generator
inline thread_local std::mt19937 random_generator(12345);

// Restart this thread's random sequence. The same seed always gives the same numbers
inline void seed_random(unsigned int seed) {
    random_generator.seed(seed);
}

inline double random_double() {
    std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(random_generator);
}

// A random double in [min, max)
inline double random_double(double min, double max) {
    return min + (max - min) * random_double();
}

// A vector with each component random in [min, max)
inline vec3 random_vec3(double min, double max) {
    return vec3(random_double(min, max), random_double(min, max), random_double(min, max));
}

// A random direction: a unit vector, every direction equally likely
inline vec3 random_unit_vector() {
    while (true) {
        vec3 p = random_vec3(-1, 1);
        double lensq = p.length_squared();
        if (1e-160 < lensq && lensq <= 1) {
            return p / std::sqrt(lensq);
        }
    }
}

// A random unit vector on the same side of the sutface as normal
inline vec3 random_on_hemisphere(const vec3& normal) { 
    vec3 on_unit_sphere = random_unit_vector();
    if (dot(on_unit_sphere, normal) > 0.0) {
        return on_unit_sphere;
    }
    return -on_unit_sphere;
}

// A random point inside the unit disk in the xy plane (z = 0)
inline vec3 random_in_unit_disk() {
    while (true) {
        vec3 p(random_double(-1, 1), random_double(-1, 1), 0);
        if (p.length_squared() < 1) {
            return p;
        }
    }
}
