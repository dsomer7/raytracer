#pragma once

#include "bvh.h"
#include "camera.h"
#include "hittable_list.h"
#include "image.h"
#include "json.h"
#include "material.h"
#include "mesh.h"
#include "scene.h"
#include "shapes.h"
#include "sphere.h"
#include "texture.h"
#include "triangle.h"
#include "vec3.h"

#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace scene_detail {

inline vec3 to_vec3(const json& value) {
    const json::array& a = value.as_array();
    if (a.size() != 3) {
        throw std::runtime_error("expected an array of three numbers");
    }
    return vec3(a[0].as_number(), a[1].as_number(), a[2].as_number());
}

// The member's value, or `fallback` if the object doesn't have it.
inline double number_or(const json& object, const std::string& key, double fallback) {
    const json* member = object.find(key);
    return member ? member->as_number() : fallback;
}

// Runs `body`; if it throws, adds `where` in front of the error message.
template <typename F>
auto with_context(const std::string& where, F body) {
    try {
        return body();
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(where + ": " + error.what());
    }
}

// Paths in a scene file are relative to the scene file's own folder.
inline std::string resolve_path(const std::filesystem::path& base_dir, const std::string& file) {
    return (base_dir / file).string();
}

inline std::shared_ptr<texture> parse_texture(const json& j, const std::filesystem::path& base_dir) {
    const std::string& type = j.at("type").as_string();
    if (type == "checker") {
        return std::make_shared<checker_texture>(j.at("scale").as_number(), to_vec3(j.at("even")),
                                                 to_vec3(j.at("odd")));
    }
    if (type == "image") {
        return std::make_shared<image_texture>(
            load_ppm(resolve_path(base_dir, j.at("file").as_string())));
    }
    throw std::runtime_error("unknown texture type \"" + type + "\"");
}

inline std::shared_ptr<material> parse_material(const json& j, const std::filesystem::path& base_dir) {
    const std::string& type = j.at("type").as_string();
    if (type == "lambertian" || type == "light") {
        bool light = type == "light";
        if (const json* tex = j.find("texture")) {
            auto t = with_context("texture", [&] { return parse_texture(*tex, base_dir); });
            return light ? std::shared_ptr<material>(std::make_shared<diffuse_light>(t))
                         : std::shared_ptr<material>(std::make_shared<lambertian>(t));
        }
        color c = to_vec3(j.at("color"));
        return light ? std::shared_ptr<material>(std::make_shared<diffuse_light>(c))
                     : std::shared_ptr<material>(std::make_shared<lambertian>(c));
    }
    if (type == "metal") {
        return std::make_shared<metal>(to_vec3(j.at("color")), number_or(j, "fuzz", 0.0));
    }
    if (type == "dielectric") {
        return std::make_shared<dielectric>(j.at("refraction_index").as_number());
    }
    throw std::runtime_error("unknown material type \"" + type + "\"");
}

inline void parse_object(const json& j, const std::map<std::string, std::shared_ptr<material>>& materials,
                         const std::filesystem::path& base_dir, hittable_list& list) {
    const std::string& material_name = j.at("material").as_string();
    auto found = materials.find(material_name);
    if (found == materials.end()) {
        throw std::runtime_error("unknown material \"" + material_name + "\"");
    }
    const std::shared_ptr<material>& mat = found->second;

    const std::string& type = j.at("type").as_string();
    if (type == "sphere") {
        list.add(std::make_shared<sphere>(to_vec3(j.at("center")), j.at("radius").as_number(), mat));
    } else if (type == "quad") {
        add_quad(list, to_vec3(j.at("corner")), to_vec3(j.at("u")), to_vec3(j.at("v")), mat);
    } else if (type == "box") {
        add_box(list, to_vec3(j.at("min")), to_vec3(j.at("max")), mat, number_or(j, "rotate", 0));
    } else if (type == "pyramid") {
        add_pyramid(list, to_vec3(j.at("base")), j.at("size").as_number(),
                    j.at("height").as_number(), mat);
    } else if (type == "mesh") {
        const json* smooth = j.find("smooth");
        add_model(list, resolve_path(base_dir, j.at("file").as_string()), to_vec3(j.at("base")),
                  j.at("height").as_number(), mat, smooth ? smooth->as_bool() : true,
                  number_or(j, "rotate", 0));
    } else {
        throw std::runtime_error("unknown object type \"" + type + "\"");
    }
}

inline void parse_camera(const json& j, camera& cam) {
    cam.aspect_ratio = number_or(j, "aspect_ratio", cam.aspect_ratio);
    cam.image_width = int(number_or(j, "width", cam.image_width));
    cam.samples_per_pixel = int(number_or(j, "samples_per_pixel", cam.samples_per_pixel));
    cam.max_depth = int(number_or(j, "max_depth", cam.max_depth));
    cam.vfov = number_or(j, "vfov", cam.vfov);
    if (const json* v = j.find("lookfrom")) cam.lookfrom = to_vec3(*v);
    if (const json* v = j.find("lookat")) cam.lookat = to_vec3(*v);
    if (const json* v = j.find("vup")) cam.vup = to_vec3(*v);
    cam.defocus_angle = number_or(j, "defocus_angle", cam.defocus_angle);
    cam.focus_dist = number_or(j, "focus_dist", cam.focus_dist);
    if (const json* v = j.find("background")) cam.background = to_vec3(*v);
}

}  // namespace scene_detail

// Builds a scene from a parsed scene file. File names inside it are relative to base_dir.
inline scene parse_scene(const json& doc, const std::filesystem::path& base_dir) {
    using namespace scene_detail;
    scene result;

    if (const json* cam = doc.find("camera")) {
        with_context("camera", [&] { parse_camera(*cam, result.cam); });
    }

    std::map<std::string, std::shared_ptr<material>> materials;
    for (const auto& [name, value] : doc.at("materials").as_object()) {
        materials[name] = with_context("material \"" + name + "\"",
                                       [&] { return parse_material(value, base_dir); });
    }

    // Objects go into a BVH, except those marked "bvh": false (huge floors: lesson 15).
    hittable_list in_bvh;
    const json::array& objects = doc.at("objects").as_array();
    for (std::size_t k = 0; k < objects.size(); ++k) {
        with_context("objects[" + std::to_string(k) + "]", [&] {
            const json* bvh = objects[k].find("bvh");
            bool use_bvh = bvh ? bvh->as_bool() : true;
            parse_object(objects[k], materials, base_dir, use_bvh ? in_bvh : result.world);
        });
    }
    if (!in_bvh.objects.empty()) {
        result.world.add(std::make_shared<bvh_node>(in_bvh));
    }
    return result;
}

inline scene load_scene(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("can't open " + path);
    }
    std::stringstream text;
    text << file.rdbuf();

    return scene_detail::with_context(path, [&] {
        json doc = parse_json(text.str());
        return parse_scene(doc, std::filesystem::path(path).parent_path());
    });
}
