#include "check.h"
#include "color.h"

#include <sstream>
#include <string>

// What write_color prints for one colour.
static std::string written(const color& c) {
    std::ostringstream out;
    write_color(out, c);
    return out.str();
}

int main() {
    CHECK(written(color(0, 0, 0)) == "0 0 0\n");
    CHECK(written(color(1, 1, 1)) == "255 255 255\n");
    CHECK(written(color(0.5, 0.25, 0.75)) == "128 64 192\n");

    // Out-of-range values are clamped instead of producing invalid bytes.
    CHECK(written(color(1.5, -0.2, 7)) == "255 0 255\n");

    return report("color_test");
}