#include "check.h"
#include "json.h"

#include <stdexcept>
#include <string>

// Parses text; returns the error message, or "" if it parsed.
static std::string json_error(const std::string& text) {
    try {
        parse_json(text);
    } catch (const std::runtime_error& error) {
        return error.what();
    }
    return "";
}

int main() {
    json doc = parse_json(R"({
        "name": "test \"scene\"",
        "count": 3,
        "scale": -1.5e2,
        "on": true,
        "off": false,
        "nothing": null,
        "point": [1, 2.5, -3],
        "empty": [],
        "nested": {"inner": {"deep": "yes"}}
    })");

    CHECK(doc.is_object());
    CHECK(doc.at("name").as_string() == "test \"scene\"");
    CHECK(near(doc.at("count").as_number(), 3));
    CHECK(near(doc.at("scale").as_number(), -150));
    CHECK(doc.at("on").as_bool() && !doc.at("off").as_bool());
    CHECK(doc.at("nothing").is_null());
    CHECK(doc.at("point").as_array().size() == 3);
    CHECK(near(doc.at("point").as_array()[1].as_number(), 2.5));
    CHECK(doc.at("empty").as_array().empty());
    CHECK(doc.at("nested").at("inner").at("deep").as_string() == "yes");
    CHECK(doc.find("missing") == nullptr);

    // Members keep the file's order.
    CHECK(doc.as_object().front().first == "name" && doc.as_object().back().first == "nested");

    // Asking for the wrong type, or a missing key, throws a clear error.
    CHECK(json_error("") != "");
    bool wrong_type = false;
    try {
        doc.at("count").as_string();
    } catch (const std::runtime_error& error) {
        wrong_type = std::string(error.what()) == "expected a string";
    }
    CHECK(wrong_type);
    bool missing = false;
    try {
        doc.at("nope");
    } catch (const std::runtime_error& error) {
        missing = std::string(error.what()) == "missing \"nope\"";
    }
    CHECK(missing);

    // Syntax errors report the line and column.
    CHECK(json_error("{\n  \"a\": 1,\n  \"b\" 2\n}").find("line 3, column 7") != std::string::npos);
    CHECK(json_error("[1, 2,]").find("unexpected character") != std::string::npos);
    CHECK(json_error("{\"a\": 1} x").find("after the end") != std::string::npos);
    CHECK(json_error("\"open").find("unterminated") != std::string::npos);
    CHECK(json_error("{a: 1}").find("key in double quotes") != std::string::npos);
    CHECK(json_error("[1 2]").find("expected ','") != std::string::npos);

    return report("json_test");
}
