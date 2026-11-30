#pragma once

#include <stdexcept>
#include <string>
#include <vector>

// What the user asked for on the command line.
struct options {
    std::string scene = "final-preview";  // a .json file, or the name of a built-in scene
    int samples_per_pixel = 0;            // 0: use the scene's own setting
    int width = 0;                        // 0: use the scene's own setting
    int threads = 0;                      // 0: one per hardware thread
    std::string output;                   // empty: write the image to standard output
    bool preview = false;                 // show the image in a window while rendering
    bool help = false;
};

inline const char* usage_text =
    "Usage: raytracer [scene] [options]\n"
    "\n"
    "  scene              a scene file (.json), or a built-in scene:\n"
    "                     final-preview (default), final, bench\n"
    "\n"
    "Options:\n"
    "  --spp N            samples per pixel (overrides the scene)\n"
    "  --width N          image width in pixels (overrides the scene)\n"
    "  --threads N        number of threads (default: all hardware threads)\n"
    "  -o, --output FILE  write the image to FILE (.png or .ppm) instead of standard output\n"
    "  --preview          show the render in a window while it's computed\n"
    "  -h, --help         show this help\n";

namespace cli_detail {

inline int to_positive_int(const std::string& option, const std::string& text) {
    std::size_t used = 0;
    int value = 0;
    try {
        value = std::stoi(text, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used != text.size() || value <= 0) {
        throw std::runtime_error(option + " needs a positive whole number, not \"" + text + "\"");
    }
    return value;
}

}  // namespace cli_detail

// Turns the command-line arguments (without the program name) into options.
// Throws std::runtime_error with a helpful message on anything it doesn't understand.
inline options parse_args(const std::vector<std::string>& args) {
    options opts;
    bool have_scene = false;

    for (std::size_t k = 0; k < args.size(); ++k) {
        const std::string& arg = args[k];

        // Options that take a value: the value is the next argument.
        auto value = [&]() -> const std::string& {
            if (k + 1 >= args.size()) {
                throw std::runtime_error(arg + " needs a value");
            }
            return args[++k];
        };

        if (arg == "-h" || arg == "--help") {
            opts.help = true;
        } else if (arg == "--spp") {
            opts.samples_per_pixel = cli_detail::to_positive_int(arg, value());
        } else if (arg == "--width") {
            opts.width = cli_detail::to_positive_int(arg, value());
        } else if (arg == "--threads") {
            opts.threads = cli_detail::to_positive_int(arg, value());
        } else if (arg == "--preview") {
            opts.preview = true;
        } else if (arg == "-o" || arg == "--output") {
            opts.output = value();
        } else if (!arg.empty() && arg[0] == '-') {
            throw std::runtime_error("unknown option " + arg);
        } else if (have_scene) {
            throw std::runtime_error("more than one scene given: " + opts.scene + " and " + arg);
        } else {
            opts.scene = arg;
            have_scene = true;
        }
    }
    return opts;
}
