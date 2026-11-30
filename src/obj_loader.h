#pragma once

#include "vec3.h"

#include <array>
#include <cstddef>
#include <fstream>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// A triangle mesh as read from a file: shared vertex positions (and maybe normals),
// and triangles that refer to them by index.
struct mesh_data {
    // One corner of a triangle: indices into positions, texture coordinates and normals
    // (-1: none).
    struct corner {
        int position = -1;
        int texcoord = -1;
        int normal = -1;
    };

    std::vector<point3> positions;
    std::vector<vec3> texcoords;  // (u, v) in x and y; z unused
    std::vector<vec3> normals;
    std::vector<std::array<corner, 3>> triangles;
};

namespace obj_detail {

// OBJ indices start at 1; negative ones count back from the last element read so far.
inline int resolve_index(const std::string& text, std::size_t count, int line_number) {
    int index = 0;
    try {
        index = std::stoi(text);
    } catch (const std::exception&) {
        throw std::runtime_error("line " + std::to_string(line_number) + ": bad index '" + text + "'");
    }

    int resolved = index > 0 ? index - 1 : int(count) + index;
    if (index == 0 || resolved < 0 || resolved >= int(count)) {
        throw std::runtime_error("line " + std::to_string(line_number) + ": index " + text +
                                 " out of range");
    }
    return resolved;
}

// One face corner: "v", "v/vt", "v//vn" or "v/vt/vn".
inline mesh_data::corner parse_corner(const std::string& token, const mesh_data& mesh,
                                      int line_number) {
    mesh_data::corner c;

    std::size_t first_slash = token.find('/');
    c.position = resolve_index(token.substr(0, first_slash), mesh.positions.size(), line_number);

    if (first_slash != std::string::npos) {
        std::size_t second_slash = token.find('/', first_slash + 1);
        std::string texcoord_text = token.substr(first_slash + 1, second_slash - first_slash - 1);
        if (!texcoord_text.empty()) {
            c.texcoord = resolve_index(texcoord_text, mesh.texcoords.size(), line_number);
        }
        if (second_slash != std::string::npos && second_slash + 1 < token.size()) {
            c.normal = resolve_index(token.substr(second_slash + 1), mesh.normals.size(),
                                     line_number);
        }
    }
    return c;
}

}  // namespace obj_detail

// Reads an OBJ mesh: "v" positions, "vt" texture coordinates, "vn" normals and "f" faces. Faces with more than
// three corners are split into triangles. Everything else is ignored.
// Throws std::runtime_error, with the line number, on malformed input.
inline mesh_data parse_obj(std::istream& in) {
    mesh_data mesh;
    std::string line;
    int line_number = 0;

    while (std::getline(in, line)) {
        ++line_number;
        std::istringstream words(line);
        std::string keyword;
        words >> keyword;

        if (keyword == "v" || keyword == "vn") {
            double x = 0, y = 0, z = 0;
            if (!(words >> x >> y >> z)) {
                throw std::runtime_error("line " + std::to_string(line_number) +
                                         ": expected three numbers");
            }
            if (keyword == "v") {
                mesh.positions.emplace_back(x, y, z);
            } else {
                mesh.normals.emplace_back(x, y, z);
            }
        } else if (keyword == "vt") {
            double u = 0, v = 0;
            if (!(words >> u >> v)) {
                throw std::runtime_error("line " + std::to_string(line_number) +
                                         ": expected two numbers");
            }
            mesh.texcoords.emplace_back(u, v, 0);
        } else if (keyword == "f") {
            std::vector<mesh_data::corner> corners;
            std::string token;
            while (words >> token) {
                corners.push_back(obj_detail::parse_corner(token, mesh, line_number));
            }
            if (corners.size() < 3) {
                throw std::runtime_error("line " + std::to_string(line_number) +
                                         ": a face needs at least three corners");
            }
            // A "fan" from the first corner: (0,1,2), (0,2,3), (0,3,4), ...
            for (std::size_t k = 1; k + 1 < corners.size(); ++k) {
                mesh.triangles.push_back({corners[0], corners[k], corners[k + 1]});
            }
        }
        // Comments (#), empty lines and keywords we don't use (o, g, s, usemtl, ...)
        // are skipped.
    }
    return mesh;
}

inline mesh_data load_obj(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("can't open " + path);
    }
    try {
        return parse_obj(file);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(path + ", " + error.what());
    }
}
