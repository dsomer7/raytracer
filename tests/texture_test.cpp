#include "check.h"
#include "image.h"
#include "interval.h"
#include "material.h"
#include "sphere.h"
#include "texture.h"
#include "triangle.h"
#include "vec3.h"

#include <memory>
#include <sstream>
#include <string>

int main() {
    // A 2×2 text PPM, with a comment in the header: red, green / blue, white.
    std::istringstream text_ppm("P3\n# a comment\n2 2\n255\n255 0 0  0 255 0\n0 0 255  255 255 255\n");
    image img = parse_ppm(text_ppm);
    CHECK(img.width == 2 && img.height == 2);
    CHECK(near(img.pixel(0, 0).x, 1) && near(img.pixel(0, 0).y, 0));  // top left: red
    CHECK(near(img.pixel(0, 1).z, 1) && near(img.pixel(0, 1).x, 0));  // bottom left: blue
    CHECK(near(img.pixel(5, -3).y, 1));  // outside: clamped to the nearest pixel (top right)

    // Stored values are gamma-encoded: 128 of 255 is about 0.25 in linear light, not 0.5.
    std::istringstream grey("P3 1 1 255 128 128 128");
    CHECK(near(parse_ppm(grey).pixel(0, 0).x, (128.0 / 255) * (128.0 / 255)));

    // The same image as binary P6.
    std::string binary = "P6\n2 2\n255\n";
    const unsigned char bytes[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
    binary.append(reinterpret_cast<const char*>(bytes), sizeof(bytes));
    std::istringstream binary_ppm(binary);
    image img6 = parse_ppm(binary_ppm);
    CHECK(near(img6.pixel(1, 0).y, 1) && near(img6.pixel(1, 1).x, 1));

    // Broken files are rejected.
    bool rejected = false;
    try {
        std::istringstream truncated("P3 2 2 255 1 2 3");
        parse_ppm(truncated);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    CHECK(rejected);

    // Image texture: u left to right, v bottom to top.
    image_texture tex(img);
    CHECK(near(tex.value(0.1, 0.9, point3()).x, 1));  // top left: red
    CHECK(near(tex.value(0.1, 0.1, point3()).z, 1));  // bottom left: blue
    CHECK(near(tex.value(0.9, 0.1, point3()).y, 1));  // bottom right: white
    CHECK(near(tex.value(1.0, 1.0, point3()).y, 1));  // u = v = 1 stays inside: top right, green

    // Solid colour and checker.
    solid_color red(color(1, 0, 0));
    CHECK(near(red.value(0.3, 0.7, point3(5, 5, 5)).x, 1));
    checker_texture checker(1.0, color(1, 1, 1), color(0, 0, 0));
    CHECK(near(checker.value(0, 0, point3(0.5, 0.5, 0.5)).x, 1));   // cell (0,0,0): even
    CHECK(near(checker.value(0, 0, point3(1.5, 0.5, 0.5)).x, 0));   // next cell in x: odd
    CHECK(near(checker.value(0, 0, point3(-0.5, 0.5, 0.5)).x, 0));  // negative side: odd too
    // A point on a cell wall, a rounding error below it, is in the same cell as the wall.
    CHECK(checker.value(0, 0, point3(0.5, -1e-17, 0.5)).x == checker.value(0, 0, point3(0.5, 0, 0.5)).x);

    // Sphere texture coordinates, like longitude and latitude.
    auto [u_top, v_top] = sphere::sphere_uv(vec3(0, 1, 0));
    CHECK(near(v_top, 1));
    auto [u_bottom, v_bottom] = sphere::sphere_uv(vec3(0, -1, 0));
    CHECK(near(v_bottom, 0));
    auto [u_x, v_x] = sphere::sphere_uv(vec3(1, 0, 0));
    CHECK(near(u_x, 0.5) && near(v_x, 0.5));
    auto [u_z, v_z] = sphere::sphere_uv(vec3(0, 0, 1));
    CHECK(near(u_z, 0.25) && near(v_z, 0.5));
    (void)u_top;
    (void)u_bottom;

    // A hit on a sphere carries its texture coordinates.
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    sphere ball(point3(0, 0, -2), 1.0, mat);
    auto rec = ball.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, infinity));
    CHECK(rec && near(rec->u, 0.25) && near(rec->v, 0.5));  // front of the sphere: +z

    // A quad's texture coordinates run from (0, 0) at its corner to (1, 1) opposite.
    hittable_list quad;
    add_quad(quad, point3(0, 0, -1), vec3(2, 0, 0), vec3(0, 2, 0), mat);
    auto near_corner = quad.hit(ray(point3(0.2, 0.2, 0), vec3(0, 0, -1)), interval(0, infinity));
    auto far_corner = quad.hit(ray(point3(1.8, 1.6, 0), vec3(0, 0, -1)), interval(0, infinity));
    CHECK(near_corner && near(near_corner->u, 0.1) && near(near_corner->v, 0.1));
    CHECK(far_corner && near(far_corner->u, 0.9) && near(far_corner->v, 0.8));

    // A textured lambertian takes its colour from the texture.
    lambertian textured(std::make_shared<checker_texture>(1.0, color(1, 1, 1), color(0, 0, 0)));
    hit_record h;
    h.p = point3(1.5, 0.5, 0.5);
    h.normal = vec3(0, 1, 0);
    auto s = textured.scatter(ray(point3(0, 5, 0), vec3(0, -1, 0)), h);
    CHECK(s && near(s->attenuation.x, 0));

    return report("texture_test");
}
