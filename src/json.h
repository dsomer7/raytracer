#pragma once

#include <cstddef>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// A JSON value: null, true/false, a number, a string, an array or an object.
class json {
    public:
        using array = std::vector<json>;
        using object = std::vector<std::pair<std::string, json>>;  // keeps the file's order

        json() = default;  // null
        json(bool b) : value(b) {}
        json(double d) : value(d) {}
        json(std::string s) : value(std::move(s)) {}
        json(array a) : value(std::move(a)) {}
        json(object o) : value(std::move(o)) {}

        bool is_null() const { return std::holds_alternative<std::nullptr_t>(value); }
        bool is_number() const { return std::holds_alternative<double>(value); }
        bool is_string() const { return std::holds_alternative<std::string>(value); }
        bool is_array() const { return std::holds_alternative<array>(value); }
        bool is_object() const { return std::holds_alternative<object>(value); }

        bool as_bool() const { return get<bool>("true or false"); }
        double as_number() const { return get<double>("a number"); }
        const std::string& as_string() const { return get<std::string>("a string"); }
        const array& as_array() const { return get<array>("an array"); }
        const object& as_object() const { return get<object>("an object"); }

        // The member with this key, or nullptr if this object has none.
        const json* find(const std::string& key) const {
            for (const auto& [k, v] : as_object()) {
                if (k == key) {
                    return &v;
                }
            }
            return nullptr;
        }

        // The member with this key; throws if it's missing.
        const json& at(const std::string& key) const {
            const json* member = find(key);
            if (!member) {
                throw std::runtime_error("missing \"" + key + "\"");
            }
            return *member;
        }

    private:
        std::variant<std::nullptr_t, bool, double, std::string, array, object> value = nullptr;

        template <typename T>
        const T& get(const char* expected) const {
            if (const T* v = std::get_if<T>(&value)) {
                return *v;
            }
            throw std::runtime_error(std::string("expected ") + expected);
        }
};

namespace json_detail {

// A recursive-descent parser: one function per kind of value.
class parser {
    public:
        explicit parser(const std::string& text) : text(text) {}

        json parse_document() {
            json result = parse_value();
            skip_whitespace();
            if (pos != text.size()) {
                fail("unexpected text after the end");
            }
            return result;
        }

    private:
        const std::string& text;
        std::size_t pos = 0;

        [[noreturn]] void fail(const std::string& message) const {
            // Report the line and column, counted from 1, like an editor does.
            int line = 1, column = 1;
            for (std::size_t k = 0; k < pos && k < text.size(); ++k) {
                if (text[k] == '\n') {
                    ++line;
                    column = 1;
                } else {
                    ++column;
                }
            }
            throw std::runtime_error("line " + std::to_string(line) + ", column " +
                                     std::to_string(column) + ": " + message);
        }

        void skip_whitespace() {
            while (pos < text.size() &&
                   (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\n' || text[pos] == '\r')) {
                ++pos;
            }
        }

        // Consumes `word` if the text continues with it.
        bool match(const std::string& word) {
            if (text.compare(pos, word.size(), word) == 0) {
                pos += word.size();
                return true;
            }
            return false;
        }

        void expect(char c) {
            skip_whitespace();
            if (pos >= text.size() || text[pos] != c) {
                fail(std::string("expected '") + c + "'");
            }
            ++pos;
        }

        json parse_value() {
            skip_whitespace();
            if (pos >= text.size()) {
                fail("unexpected end of file");
            }
            char c = text[pos];
            if (c == '{') return parse_object();
            if (c == '[') return parse_array();
            if (c == '"') return json(parse_string());
            if (c == '-' || (c >= '0' && c <= '9')) return parse_number();
            if (match("true")) return json(true);
            if (match("false")) return json(false);
            if (match("null")) return json();
            fail("unexpected character");
        }

        json parse_object() {
            json::object members;
            expect('{');
            skip_whitespace();
            if (match("}")) {
                return json(std::move(members));
            }
            while (true) {
                skip_whitespace();
                if (pos >= text.size() || text[pos] != '"') {
                    fail("expected a key in double quotes");
                }
                std::string key = parse_string();
                expect(':');
                members.emplace_back(std::move(key), parse_value());
                skip_whitespace();
                if (match("}")) {
                    return json(std::move(members));
                }
                expect(',');
            }
        }

        json parse_array() {
            json::array elements;
            expect('[');
            skip_whitespace();
            if (match("]")) {
                return json(std::move(elements));
            }
            while (true) {
                elements.push_back(parse_value());
                skip_whitespace();
                if (match("]")) {
                    return json(std::move(elements));
                }
                expect(',');
            }
        }

        std::string parse_string() {
            ++pos;  // the opening quote
            std::string result;
            while (true) {
                if (pos >= text.size()) {
                    fail("unterminated string");
                }
                char c = text[pos++];
                if (c == '"') {
                    return result;
                }
                if (c == '\\') {
                    if (pos >= text.size()) {
                        fail("unterminated string");
                    }
                    char escaped = text[pos++];
                    switch (escaped) {
                        case '"': result += '"'; break;
                        case '\\': result += '\\'; break;
                        case '/': result += '/'; break;
                        case 'n': result += '\n'; break;
                        case 't': result += '\t'; break;
                        default: fail("unsupported escape sequence");
                    }
                } else {
                    result += c;
                }
            }
        }

        json parse_number() {
            const char* start = text.c_str() + pos;
            char* end = nullptr;
            double number = std::strtod(start, &end);
            if (end == start) {
                fail("bad number");
            }
            pos += std::size_t(end - start);
            return json(number);
        }
};

}  // namespace json_detail

// Parses JSON text. Throws std::runtime_error with the line and column on errors.
inline json parse_json(const std::string& text) {
    return json_detail::parser(text).parse_document();
}
