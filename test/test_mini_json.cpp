#include "check.h"
#include "mini_json.h"

using kit::json::Flat;
using kit::json::Object;

TEST(mini_json_quote_escapes) {
    CHECK_STR(kit::json::quote("abc"), "\"abc\"");
    CHECK_STR(kit::json::quote("a\"b\\c"), "\"a\\\"b\\\\c\"");
    CHECK_STR(kit::json::quote("line\nbreak\ttab\r"), "\"line\\nbreak\\ttab\\r\"");
    CHECK_STR(kit::json::quote(std::string("x\x01y", 3)), "\"x\\u0001y\"");
    CHECK_STR(kit::json::quote("Gr\xC3\xBC\xC3\x9F" "e"), "\"Gr\xC3\xBC\xC3\x9F" "e\"");  // UTF-8 stays as it is
    CHECK_STR(kit::json::quote(""), "\"\"");
}

TEST(mini_json_object_writer) {
    Object o;
    o.str("name", "A \"net\"").num("rssi", -61).boolean("secured", true).raw("list", "[1,2]");
    CHECK_STR(o.dump(), "{\"name\":\"A \\\"net\\\"\",\"rssi\":-61,\"secured\":true,\"list\":[1,2]}");
    CHECK_STR(Object().dump(), "{}");
    CHECK_STR(Object().boolean("ok", false).dump(), "{\"ok\":false}");
}

TEST(mini_json_array_writer) {
    CHECK_STR(kit::json::array({}), "[]");
    CHECK_STR(kit::json::array({Object().num("a", 1).dump(), Object().num("a", 2).dump()}), "[{\"a\":1},{\"a\":2}]");
}

TEST(mini_json_flat_reads_string_fields) {
    Flat f;
    CHECK(f.parse(" { \"ssid\" : \"My Net\" , \"password\":\"p\\\"w\\u00e4\" , \"n\": 5 } "));
    std::string v;
    CHECK(f.getString("ssid", v));
    CHECK_STR(v, "My Net");
    CHECK(f.getString("password", v));
    CHECK_STR(v, "p\"w\xC3\xA4");
    CHECK(!f.getString("n", v));  // a number is not a string
    CHECK(f.has("n"));
    CHECK(!f.has("missing"));
    CHECK(!f.getString("missing", v));
}

TEST(mini_json_flat_skips_nested_values_and_strings_with_brackets) {
    Flat f;
    CHECK(f.parse("{\"a\":{\"b\":\"}\",\"c\":[1,{\"d\":\"]\"}]},\"s\":\"ok\",\"t\":true,\"u\":null,\"v\":-1.5e3}"));
    std::string v;
    CHECK(f.getString("s", v));
    CHECK_STR(v, "ok");
    CHECK(f.has("a") && f.has("t") && f.has("u") && f.has("v"));
    CHECK(!f.getString("b", v));  // only the top level
}

TEST(mini_json_flat_surrogate_pairs) {
    Flat f;
    CHECK(f.parse("{\"e\":\"\\ud83d\\ude00\"}"));
    std::string v;
    CHECK(f.getString("e", v));
    CHECK_STR(v, "\xF0\x9F\x98\x80");
}

TEST(mini_json_flat_refuses_what_is_not_an_object) {
    const char* bad[] = {"", "[]", "\"x\"", "{", "{\"a\"}", "{\"a\":}", "{\"a\":\"x\"", "{\"a\":\"x\",}", "{a:1}", "{\"a\":\"\\q\"}", "{\"a\":\"\\u12\"}",
                         "{\"a\":1} x", "{\"a\":[1,2}", "{\"a\":\"x\" \"b\":\"y\"}"};
    for (const char* b : bad) {
        Flat f;
        CHECK(!f.parse(b));
    }
}

TEST(mini_json_flat_takes_the_last_of_a_repeated_key_and_empty_object) {
    Flat f;
    CHECK(f.parse("{\"a\":\"1\",\"a\":\"2\"}"));
    std::string v;
    CHECK(f.getString("a", v));
    CHECK_STR(v, "2");
    Flat e;
    CHECK(e.parse("{}"));
    CHECK(!e.has("a"));
}

TEST(mini_json_flat_nesting_is_bounded) {
    std::string deep = "{\"a\":";
    for (int i = 0; i < 200; i++) deep += "[";
    for (int i = 0; i < 200; i++) deep += "]";
    deep += "}";
    Flat f;
    CHECK(!f.parse(deep));  // a body that deep is not a request of this device
}
