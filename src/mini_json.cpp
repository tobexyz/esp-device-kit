#include "mini_json.h"

#include <cstdio>

namespace kit {
namespace json {

std::string quote(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += (char)c;
                }
        }
    }
    return out + "\"";
}

void Object::key(const char* k) {
    if (!body_.empty()) body_ += ",";
    body_ += quote(k) + ":";
}
Object& Object::str(const char* k, const std::string& v) {
    key(k);
    body_ += quote(v);
    return *this;
}
Object& Object::num(const char* k, int64_t v) {
    key(k);
    body_ += std::to_string(v);
    return *this;
}
Object& Object::boolean(const char* k, bool v) {
    key(k);
    body_ += v ? "true" : "false";
    return *this;
}
Object& Object::raw(const char* k, const std::string& j) {
    key(k);
    body_ += j;
    return *this;
}

std::string array(const std::vector<std::string>& items) {
    std::string out = "[";
    for (size_t i = 0; i < items.size(); i++) {
        if (i > 0) out += ",";
        out += items[i];
    }
    return out + "]";
}

namespace {

const int kMaxDepth = 32;

struct Reader {
    const std::string& t;
    size_t i = 0;
    explicit Reader(const std::string& text) : t(text) {}

    void ws() {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\n' || t[i] == '\r')) i++;
    }
    bool eat(char c) {
        ws();
        if (i < t.size() && t[i] == c) {
            i++;
            return true;
        }
        return false;
    }
    static int hexv(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }
    bool hex4(unsigned& v) {
        if (i + 4 > t.size()) return false;
        v = 0;
        for (int k = 0; k < 4; k++) {
            int h = hexv(t[i + k]);
            if (h < 0) return false;
            v = v * 16 + (unsigned)h;
        }
        i += 4;
        return true;
    }
    static void utf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += (char)cp;
        else if (cp < 0x800) {
            out += (char)(0xC0 | (cp >> 6));
            out += (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += (char)(0xE0 | (cp >> 12));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        } else {
            out += (char)(0xF0 | (cp >> 18));
            out += (char)(0x80 | ((cp >> 12) & 0x3F));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        }
    }
    /// A string; the opening quote is at i.
    bool string(std::string& out) {
        ws();
        if (i >= t.size() || t[i] != '"') return false;
        i++;
        out.clear();
        while (i < t.size()) {
            unsigned char c = (unsigned char)t[i++];
            if (c == '"') return true;
            if (c < 0x20) return false;
            if (c != '\\') {
                out += (char)c;
                continue;
            }
            if (i >= t.size()) return false;
            char e = t[i++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned cp;
                    if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp < 0xDC00) {  // a high surrogate: the low one has to follow
                        unsigned lo;
                        if (i + 2 > t.size() || t[i] != '\\' || t[i + 1] != 'u') return false;
                        i += 2;
                        if (!hex4(lo) || lo < 0xDC00 || lo >= 0xE000) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    } else if (cp >= 0xDC00 && cp < 0xE000) {
                        return false;
                    }
                    utf8(out, cp);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }
    /// A value of any kind, skipped.
    bool skip(int depth) {
        if (depth > kMaxDepth) return false;
        ws();
        if (i >= t.size()) return false;
        char c = t[i];
        if (c == '"') {
            std::string s;
            return string(s);
        }
        if (c == '{' || c == '[') {
            char close = c == '{' ? '}' : ']';
            i++;
            if (eat(close)) return true;
            while (true) {
                if (c == '{') {
                    std::string k;
                    if (!string(k) || !eat(':')) return false;
                }
                if (!skip(depth + 1)) return false;
                if (eat(',')) continue;
                return eat(close);
            }
        }
        // a number, true, false, null: a run of the characters those use
        size_t start = i;
        while (i < t.size() && ((t[i] >= '0' && t[i] <= '9') || (t[i] >= 'a' && t[i] <= 'z') || t[i] == '-' || t[i] == '+' || t[i] == '.' || t[i] == 'E')) i++;
        if (i == start) return false;
        std::string word = t.substr(start, i - start);
        if (word == "true" || word == "false" || word == "null") return true;
        char* end = nullptr;
        strtod(word.c_str(), &end);
        return end != nullptr && *end == 0;
    }
};

}  // namespace

bool Flat::parse(const std::string& text) {
    strings_.clear();
    others_.clear();
    Reader r(text);
    if (!r.eat('{')) return false;
    if (!r.eat('}')) {
        while (true) {
            std::string k;
            if (!r.string(k) || !r.eat(':')) return false;
            r.ws();
            if (r.i < text.size() && text[r.i] == '"') {
                std::string v;
                if (!r.string(v)) return false;
                others_.erase(k);
                strings_[k] = v;
            } else {
                if (!r.skip(1)) return false;
                strings_.erase(k);
                others_[k] = true;
            }
            if (r.eat(',')) continue;
            if (!r.eat('}')) return false;
            break;
        }
    }
    r.ws();
    return r.i == text.size();
}

bool Flat::getString(const std::string& key, std::string& out) const {
    auto it = strings_.find(key);
    if (it == strings_.end()) return false;
    out = it->second;
    return true;
}

}  // namespace json
}  // namespace kit
