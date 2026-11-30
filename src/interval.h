#pragma once

#include <limits>

inline constexpr double infinity = std::numeric_limits<double>::infinity();

// A range of real numbers, from min to max
struct interval {
    double min = +infinity;    // the default interval is empty
    double max = -infinity;

    constexpr interval() = default;
    constexpr interval(double min, double max) : min(min), max(max) {}

    // The smallest interval that contains both a and b
    constexpr interval(const interval& a, const interval& b)
        : min(a.min <= b.min ? a.min : b.min), max(a.max >= b.max ? a.max : b.max) {}

    constexpr double size() const { return max - min; }

    // The interval made wider by delta (half on each side)
    constexpr interval expand(double delta) const { return interval(min - delta / 2, max + delta / 2); }

    // min <= x <= max: the end points count
    constexpr bool contains(double x) const { return min <= x && x <= max; }

    // min < x < max: the end points do not count
    constexpr bool surrounds(double x) const { return min < x && x < max; }

    // x pushed into the range if it's outside
    constexpr double clamp(double x) const {
        if (x < min) return min;
        if (x > max) return max;
        return x;
    };

    static const interval empty;
    static const interval universe;
};

inline constexpr interval interval::empty = interval(+infinity, -infinity);
inline constexpr interval interval::universe = interval(-infinity, +infinity);