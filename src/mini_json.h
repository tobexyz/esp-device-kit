// The little JSON that the kit's own routes need, so that the kit depends on no JSON library of a protocol: a writer for flat objects and arrays, and a reader of the top
// level of an object (strings and the presence of other values). A product that needs more uses its own JSON library and gives the kit strings (web_core::sendJson, readBody).
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace kit {
namespace json {

/// {@code s} as a JSON string with the quotes; control characters, the quote and the backslash are escaped, UTF-8 stays as it is.
std::string quote(const std::string& s);

/// An object that is written key by key; the values of {@link #raw} are JSON that the caller made.
class Object {
public:
    Object& str(const char* key, const std::string& value);
    Object& num(const char* key, int64_t value);
    Object& boolean(const char* key, bool value);
    Object& raw(const char* key, const std::string& json);
    std::string dump() const { return "{" + body_ + "}"; }

private:
    void key(const char* k);
    std::string body_;
};

/// An array of JSON values (each given as its text).
std::string array(const std::vector<std::string>& items);

/// The top level of a JSON object: which keys it has and the value of those that are strings. Anything nested is skipped (up to 32 levels).
class Flat {
public:
    /// @return false if {@code text} is not one JSON object (nothing else may follow it)
    bool parse(const std::string& text);
    bool has(const std::string& key) const { return strings_.count(key) != 0 || others_.count(key) != 0; }
    /// @return true if the key is there and its value is a string
    bool getString(const std::string& key, std::string& out) const;

private:
    std::map<std::string, std::string> strings_;
    std::map<std::string, bool> others_;
};

}  // namespace json
}  // namespace kit
