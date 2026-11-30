#include "check.h"
#include "interval.h"
#include "json.h"
#include "scene_file.h"

#include <filesystem>
#include <stdexcept>
#include <string>

// Builds a scene from JSON text; returns the error message, or "" if it worked.
static std::string scene_error(const std::string& text) {
    try {
        parse_scene(parse_json(text), ".");
    } catch (const std::runtime_error& error) {
        return error.what();
    }
    return "";
}

int main() {
    scene s = parse_scene(parse_json(R"({
        "camera": {"width": 320, "aspect_ratio": 2.0, "vfov": 50, "lookfrom": [0, 1, 5],
                   "background": [0.1, 0.2, 0.3]},
        "materials": {
            "red":   {"type": "lambertian", "color": [1, 0, 0]},
            "check": {"type": "lambertian",
                      "texture": {"type": "checker", "scale": 1, "even": [1, 1, 1], "odd": [0, 0, 0]}},
            "lamp":  {"type": "light", "color": [4, 4, 4]},
            "steel": {"type": "metal", "color": [0.8, 0.8, 0.8]},
            "glass": {"type": "dielectric", "refraction_index": 1.5}
        },
        "objects": [
            {"type": "sphere", "center": [0, 0, -2], "radius": 0.5, "material": "red"},
            {"type": "box", "min": [2, 0, -3], "max": [3, 1, -2], "rotate": 30, "material": "steel"},
            {"type": "pyramid", "base": [-2, 0, -3], "size": 1, "height": 1, "material": "glass"},
            {"type": "quad", "corner": [-50, 0, 50], "u": [100, 0, 0], "v": [0, 0, -100],
             "material": "check", "bvh": false}
        ]
    })"), ".");

    // Camera settings that are given are used; the others keep the camera's defaults.
    CHECK(s.cam.image_width == 320 && near(s.cam.aspect_ratio, 2.0) && near(s.cam.vfov, 50));
    CHECK(near(s.cam.lookfrom.y, 1) && near(s.cam.lookat.z, -1));  // lookat: the default
    CHECK(s.cam.background.has_value() && near(s.cam.background->z, 0.3));

    // The world: the floor quad (two triangles) outside the BVH, then the BVH itself.
    CHECK(s.world.objects.size() == 3);

    // The sphere is where the file says.
    auto rec = s.world.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0.001, infinity));
    CHECK(rec && near(rec->t, 1.5));

    // Errors say where in the file the problem is.
    const std::string base = R"("materials": {"red": {"type": "lambertian", "color": [1, 0, 0]}})";
    CHECK(scene_error("{" + base + R"(, "objects": [{"type": "sphere", "center": [0,0,0], "material": "red"}]})") ==
          "objects[0]: missing \"radius\"");
    CHECK(scene_error("{" + base + R"(, "objects": [{"type": "sphere", "center": [0,0,0], "radius": 1, "material": "blue"}]})") ==
          "objects[0]: unknown material \"blue\"");
    CHECK(scene_error("{" + base + R"(, "objects": [{"type": "cone", "material": "red"}]})") ==
          "objects[0]: unknown object type \"cone\"");
    CHECK(scene_error("{" + base + R"(, "objects": [{"type": "sphere", "center": [0,0], "radius": 1, "material": "red"}]})") ==
          "objects[0]: expected an array of three numbers");
    CHECK(scene_error(R"({"materials": {"x": {"type": "plastic"}}, "objects": []})") ==
          "material \"x\": unknown material type \"plastic\"");
    CHECK(scene_error(R"({"materials": {}})") == "missing \"objects\"");
    CHECK(scene_error(R"({"camera": {"width": "big"}, "materials": {}, "objects": []})") ==
          "camera: expected a number");

    // A missing scene file names the file.
    bool missing = false;
    try {
        load_scene("no/such/scene.json");
    } catch (const std::runtime_error& error) {
        missing = std::string(error.what()) == "can't open no/such/scene.json";
    }
    CHECK(missing);

    return report("scene_file_test");
}
