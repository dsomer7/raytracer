#include "check.h"
#include "cli.h"

#include <stdexcept>
#include <string>
#include <vector>

// Parses args; returns the error message, or "" if they parsed.
static std::string cli_error(const std::vector<std::string>& args) {
    try {
        parse_args(args);
    } catch (const std::runtime_error& error) {
        return error.what();
    }
    return "";
}

int main() {
    // No arguments: the defaults.
    options none = parse_args({});
    CHECK(none.scene == "final-preview");
    CHECK(none.samples_per_pixel == 0 && none.width == 0 && none.threads == 0);
    CHECK(none.output.empty() && !none.help);

    // Everything, in any order.
    options all = parse_args({"--spp", "64", "scenes/room.json", "-o", "out.ppm", "--threads", "8",
                              "--width", "1920"});
    CHECK(all.scene == "scenes/room.json");
    CHECK(all.samples_per_pixel == 64);
    CHECK(all.threads == 8);
    CHECK(all.width == 1920);
    CHECK(all.output == "out.ppm");

    CHECK(parse_args({"--output", "a.ppm"}).output == "a.ppm");
    CHECK(parse_args({"-h"}).help && parse_args({"--help"}).help);
    CHECK(parse_args({"--preview"}).preview && !parse_args({}).preview);

    // Mistakes get a message that says what's wrong.
    CHECK(cli_error({"--spp"}) == "--spp needs a value");
    CHECK(cli_error({"--spp", "lots"}).find("positive whole number") != std::string::npos);
    CHECK(cli_error({"--spp", "12x"}).find("positive whole number") != std::string::npos);
    CHECK(cli_error({"--threads", "0"}).find("positive whole number") != std::string::npos);
    CHECK(cli_error({"--threads", "-4"}).find("positive whole number") != std::string::npos);
    CHECK(cli_error({"--fast"}) == "unknown option --fast");
    CHECK(cli_error({"a.json", "b.json"}).find("more than one scene") != std::string::npos);

    return report("cli_test");
}
