#include "check.h"
#include "interval.h"
#include "material.h"
#include "mesh.h"
#include "obj_loader.h"
#include "triangle.h"
#include "vec3.h"

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

// Parses OBJ text; returns the error message, or "" if it parsed.
static std::string parse_error(const std::string& text) {
    std::istringstream in(text);
    try {
        parse_obj(in);
    } catch (const std::runtime_error& error) {
        return error.what();
    }
    return "";
}

int main() {
    // A unit square made of one quad, with a comment, an empty line and an unknown keyword.
    std::istringstream square(
        "# a square\n"
        "\n"
        "o square\n"
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 1 1 0\n"
        "v 0 1 0\n"
        "f 1 2 3 4\n");
    mesh_data mesh = parse_obj(square);
    CHECK(mesh.positions.size() == 4);
    CHECK(mesh.triangles.size() == 2);  // the quad became two triangles
    CHECK(mesh.triangles[1][0].position == 0 && mesh.triangles[1][1].position == 2 &&
          mesh.triangles[1][2].position == 3);
    CHECK(mesh.triangles[0][0].normal == -1);  // no normals in this file

    // All four corner formats, and negative (relative) indices.
    std::istringstream formats(
        "v 0 0 0\nv 1 0 0\nv 0 1 0\n"
        "vt 0 0\nvt 1 0\nvt 0 1\n"
        "vn 0 0 1\n"
        "f 1 2 3\n"
        "f 1/1 2/2 3/3\n"
        "f 1//1 2//1 3//1\n"
        "f -3/-3/-1 -2/-2/-1 -1/-1/-1\n");
    mesh_data f = parse_obj(formats);
    CHECK(f.triangles.size() == 4);
    CHECK(f.texcoords.size() == 3 && near(f.texcoords[2].y, 1));
    CHECK(f.triangles[0][0].texcoord == -1 && f.triangles[0][0].normal == -1);
    CHECK(f.triangles[1][2].position == 2 && f.triangles[1][2].texcoord == 2 &&
          f.triangles[1][2].normal == -1);
    CHECK(f.triangles[2][0].texcoord == -1 && f.triangles[2][0].normal == 0);
    CHECK(f.triangles[3][0].position == 0 && f.triangles[3][0].texcoord == 0);
    CHECK(f.triangles[3][2].position == 2 && f.triangles[3][1].normal == 0);
    // A texture index that doesn't exist is an error too.
    CHECK(parse_error("v 0 0 0\nvt 0 0\nf 1/1 1/2 1/1\n").find("out of range") != std::string::npos);

    // Errors say what's wrong and on which line.
    CHECK(parse_error("v 0 0 0\nv 1 0 0\nf 1 2 3\n").find("line 3") != std::string::npos);
    CHECK(parse_error("v 0 0\n").find("line 1") != std::string::npos);
    CHECK(parse_error("v 0 0 0\nf 1 1\n").find("three corners") != std::string::npos);
    CHECK(parse_error("v 0 0 0\nf 1 x 1\n").find("bad index") != std::string::npos);
    CHECK(parse_error("v 0 0 0\nf 0 1 1\n").find("out of range") != std::string::npos);
    CHECK(parse_error("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n") == "");

    // Vertex normals of a flat square all point along +z (counter-clockwise seen from +z).
    compute_vertex_normals(mesh);
    CHECK(mesh.normals.size() == 4);
    CHECK(near(mesh.normals[2].z, 1) && near(mesh.normals[2].x, 0));
    CHECK(mesh.triangles[0][1].normal == 1);

    // fit_mesh: 3 units tall, bottom centre at (5, 1, 0).
    fit_mesh(mesh, point3(5, 1, 0), 3.0);
    CHECK(near(mesh.positions[0].x, 3.5) && near(mesh.positions[0].y, 1));
    CHECK(near(mesh.positions[2].x, 6.5) && near(mesh.positions[2].y, 4));

    // Rotating 90° counter-clockwise (seen from above) turns +x into -z, and keeps y.
    mesh_data turn;
    turn.positions.push_back(point3(1, 2, 0));
    turn.normals.push_back(vec3(1, 0, 0));
    rotate_mesh_y(turn, 90);
    CHECK(near(turn.positions[0].x, 0) && near(turn.positions[0].y, 2) && near(turn.positions[0].z, -1));
    CHECK(near(turn.normals[0].z, -1));

    // A smooth triangle blends its corner normals; a flat one doesn't.
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    const point3 a(-1, -1, -2), b(1, -1, -2), c(0, 1, -2);
    const triangle smooth(a, b, c, unit_vector(vec3(-1, 0, 1)), unit_vector(vec3(1, 0, 1)),
                          vec3(0, 0, 1), mat);
    auto left = smooth.hit(ray(point3(-0.9, -0.95, 0), vec3(0, 0, -1)), interval(0, infinity));
    auto right = smooth.hit(ray(point3(0.9, -0.95, 0), vec3(0, 0, -1)), interval(0, infinity));
    CHECK(left && right);
    if (left && right) {
        CHECK(left->normal.x < -0.5 && right->normal.x > 0.5);  // tilted towards their corners
        CHECK(near(left->normal.length(), 1));
        CHECK(left->front_face);
    }
    // Hit from behind: the shading normal is flipped to face the ray, like a flat one.
    auto back = smooth.hit(ray(point3(-0.9, -0.95, -4), vec3(0, 0, 1)), interval(0, infinity));
    CHECK(back && !back->front_face && back->normal.z < 0);

    return report("obj_test");
}
