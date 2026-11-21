#pragma once

#include <cmath>
#include <iostream>

// A tiny test helper. We don't use assert(): Release builds define NDEBUG,
// which removes every assert() — the test would silently check nothing.
inline int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK failed: " #cond \
                      << '\n';                                                   \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

inline bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

// Call at the end of main: prints a summary and returns the exit code.
inline int report(const char* test_name) {
    if (failures == 0) {
        std::cout << test_name << ": all checks passed\n";
        return 0;
    }
    std::cout << test_name << ": " << failures << " check(s) failed\n";
    return 1;
}