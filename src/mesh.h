#pragma once

#include "aabb.h"
#include "hittable_list.h"
#include "material.h"
#include "obj_loader.h"
#include "triangle.h"
#include "vec3.h"

#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <string>

// Gives every vertex a normal: the average of the normals of the triangles around it,
// weighted by their area. Used for meshes whose file has no normals.
inline void compute_vertex_normals(mesh_data& mesh) {
    mesh.normals.assign(mesh.positions.size(), vec3(0, 0, 0));

    for (auto& tri : mesh.triangles) {
        const point3& a = mesh.positions[tri[0].position];
        const point3& b = mesh.positions[tri[1].position];
        const point3& c = mesh.positions[tri[2].position];
        vec3 face_normal = cross(b - a, c - a);  // length = 2 × area: big triangles count more
        for (auto& corner : tri) {
            mesh.normals[corner.position] += face_normal;
            corner.normal = corner.position;
        }
    }

    for (vec3& n : mesh.normals) {
        if (!n.near_zero()) {
            n = unit_vector(n);
        }
    }
}

// Scales and moves the mesh so it is `height` tall, with the centre of its bottom at `base`.
inline void fit_mesh(mesh_data& mesh, const point3& base, double height) {
    aabb box;
    for (const point3& p : mesh.positions) {
        box = aabb(box, aabb(p, p));
    }

    double scale = height / box.y.size();
    point3 bottom_center((box.x.min + box.x.max) / 2, box.y.min, (box.z.min + box.z.max) / 2);

    for (point3& p : mesh.positions) {
        p = base + scale * (p - bottom_center);
    }
}

// Adds the mesh's triangles to the list, smooth wherever the mesh has normals.
inline void add_mesh(hittable_list& list, const mesh_data& mesh,
                     const std::shared_ptr<material>& mat) {
    for (const auto& tri : mesh.triangles) {
        const point3& a = mesh.positions[tri[0].position];
        const point3& b = mesh.positions[tri[1].position];
        const point3& c = mesh.positions[tri[2].position];

        std::shared_ptr<triangle> t;
        bool has_normals = tri[0].normal >= 0 && tri[1].normal >= 0 && tri[2].normal >= 0;
        if (has_normals) {
            t = std::make_shared<triangle>(a, b, c, mesh.normals[tri[0].normal],
                                           mesh.normals[tri[1].normal],
                                           mesh.normals[tri[2].normal], mat);
        } else {
            t = std::make_shared<triangle>(a, b, c, mat);
        }

        bool has_texcoords = tri[0].texcoord >= 0 && tri[1].texcoord >= 0 && tri[2].texcoord >= 0;
        if (has_texcoords) {
            const vec3& ta = mesh.texcoords[tri[0].texcoord];
            const vec3& tb = mesh.texcoords[tri[1].texcoord];
            const vec3& tc = mesh.texcoords[tri[2].texcoord];
            t->set_texture_coords(ta.x, ta.y, tb.x, tb.y, tc.x, tc.y);
        }
        list.add(t);
    }
}

// Turns the mesh around the y axis (the vertical) by `degrees`, counter-clockwise seen
// from above. Normals turn with it.
inline void rotate_mesh_y(mesh_data& mesh, double degrees) {
    double radians = degrees * std::numbers::pi / 180.0;
    double cos_a = std::cos(radians);
    double sin_a = std::sin(radians);
    auto rotate = [&](vec3& p) { p = vec3(cos_a * p.x + sin_a * p.z, p.y, -sin_a * p.x + cos_a * p.z); };

    for (point3& p : mesh.positions) {
        rotate(p);
    }
    for (vec3& n : mesh.normals) {
        rotate(n);
    }
}

// Loads an OBJ file, places it, and adds it to the list. Returns the number of triangles.
inline std::size_t add_model(hittable_list& list, const std::string& path, const point3& base,
                             double height, const std::shared_ptr<material>& mat,
                             bool smooth = true, double rotate_degrees = 0) {
    mesh_data mesh = load_obj(path);
    rotate_mesh_y(mesh, rotate_degrees);
    fit_mesh(mesh, base, height);
    if (smooth && mesh.normals.empty()) {
        compute_vertex_normals(mesh);
    }
    if (!smooth) {
        for (auto& tri : mesh.triangles) {
            for (auto& corner : tri) {
                corner.normal = -1;  // ignore any normals: flat shading
            }
        }
    }
    add_mesh(list, mesh, mat);
    return mesh.triangles.size();
}
