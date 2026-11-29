#pragma once

#include <cmath>
#include <iostream>

struct vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    constexpr vec3() = default;
    constexpr vec3(double x, double y, double z) : x(x), y(y), z(z) {}
    
    constexpr vec3 operator-() const { 
        return {-x, -y, -z}; 
    }

    constexpr double operator[](int i) const { 
        return i == 0 ? x: (i == 1 ? y : z); 
    }

    constexpr vec3& operator+=(const vec3& v) {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }

    constexpr vec3& operator*=(double t) {
        x *= t;
        y *= t;
        z *= t;
        return *this;
    }

    constexpr vec3& operator/=(double t) {
        return *this *= 1/t;
    }

    constexpr double length_squared() const {
        return x*x + y*y + z*z;
    }

    double length() const {
        return std::sqrt(length_squared());
    }

    // True if the vector is very close to zero in every direction
    constexpr bool near_zero() const {
        constexpr double s = 1e-8;
        return (x > -s && x < s) && (y > -s && y < s) && (z > -s && z < s);
    }
};

using point3 = vec3;

inline std::ostream& operator<<(std::ostream& out, const vec3& v) {
    return out << v.x << ' ' << v.y << ' ' << v.z;
}

constexpr vec3 operator+(const vec3& u, const vec3& v) {
    return {u.x + v.x, u.y + v.y, u.z + v.z};
}

constexpr vec3 operator-(const vec3& u, const vec3& v) {
    return {u.x - v.x, u.y - v.y, u.z - v.z};
}

constexpr vec3 operator*(const vec3& u, const vec3& v) {
    return {u.x * v.x, u.y * v.y, u.z * v.z};
}

constexpr vec3 operator*(double t, const vec3& v) {
    return {t*v.x, t*v.y, t*v.z};
}

constexpr vec3 operator*(const vec3& v, double t) {
    return t * v;
}

constexpr vec3 operator/(const vec3& v, double t) {
    return (1/t) * v;
}

constexpr double dot(const vec3& u, const vec3& v) {
    return u.x * v.x + u.y * v.y + u.z * v.z;
}

constexpr vec3 cross(const vec3& u, const vec3& v) {
    return {u.y * v.z - u.z * v.y,
            u.z * v.x - u.x * v.z,
            u.x * v.y - u.y * v.x};
}

inline vec3 unit_vector(const vec3& v) {
    return v / v.length();
}

// v mirrored at a surface with unit normal n
constexpr vec3 reflect(const vec3& v, const vec3& n) {
    return v - 2 * dot(v, n) * n;
}

// The direction of unit vector uv after passing through a surface woth unit normal n, 
// from a material with refraction index eta_i into one with eta_t. Snell's Law
inline vec3 refract(const vec3& uv, const vec3& n, double etai_over_etat) {
    double cos_theta = std::fmin(dot(-uv, n), 1.0);
    vec3 r_out_perp = etai_over_etat * (uv + cos_theta * n);
    vec3 r_out_parallel = -std::sqrt(std::fabs(1.0 - r_out_perp.length_squared())) * n;
    return r_out_perp + r_out_parallel;
}