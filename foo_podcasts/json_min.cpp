#include "stdafx.h"
#include "json_min.h"
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cmath>

namespace json_min {

namespace {

struct Parser {
    const char* p;
    const char* end;
    std::string error;

    void skip_ws() {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
            ++p;
        }
    }

    static void append_utf8(std::string& out, uint32_t cp) {
        if (cp <= 0x7F) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    bool parse_hex4(uint32_t& out) {
        if (end - p < 4) return false;
        uint32_t val = 0;
        for (int i = 0; i < 4; ++i) {
            char c = p[i];
            val <<= 4;
            if (c >= '0' && c <= '9') val |= (c - '0');
            else if (c >= 'a' && c <= 'f') val |= (c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') val |= (c - 'A' + 10);
            else return false;
        }
        p += 4;
        out = val;
        return true;
    }

    bool parse_string(std::string& out) {
        if (p >= end || *p != '"') { error = "Expected '\"'"; return false; }
        ++p;
        out.clear();
        while (p < end) {
            char c = *p++;
            if (c == '"') return true;
            if (c == '\\') {
                if (p >= end) { error = "Unterminated escape"; return false; }
                char esc = *p++;
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        uint32_t cp = 0;
                        if (!parse_hex4(cp)) { error = "Invalid unicode escape"; return false; }
                        if (cp >= 0xD800 && cp <= 0xDBFF && end - p >= 2 && p[0] == '\\' && p[1] == 'u') {
                            p += 2;
                            uint32_t low = 0;
                            if (!parse_hex4(low)) { error = "Invalid surrogate pair"; return false; }
                            if (low >= 0xDC00 && low <= 0xDFFF) {
                                cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                            }
                        }
                        append_utf8(out, cp);
                        break;
                    }
                    default: error = "Unknown escape"; return false;
                }
            } else {
                out.push_back(c);
            }
        }
        error = "Unterminated string";
        return false;
    }

    bool parse_value(Value& out, int depth = 0) {
        if (depth > 128) { error = "Max nesting depth exceeded"; return false; }
        skip_ws();
        if (p >= end) { error = "Unexpected EOF"; return false; }
        char c = *p;
        if (c == 'n') {
            if (end - p >= 4 && memcmp(p, "null", 4) == 0) { p += 4; out = Value::make_null(); return true; }
            error = "Invalid literal"; return false;
        }
        if (c == 't') {
            if (end - p >= 4 && memcmp(p, "true", 4) == 0) { p += 4; out = Value::make_bool(true); return true; }
            error = "Invalid literal"; return false;
        }
        if (c == 'f') {
            if (end - p >= 5 && memcmp(p, "false", 5) == 0) { p += 5; out = Value::make_bool(false); return true; }
            error = "Invalid literal"; return false;
        }
        if (c == '"') {
            out = Value::make_string({});
            return parse_string(out.str_val);
        }
        if (c == '[') {
            ++p;
            out = Value::make_array();
            skip_ws();
            if (p < end && *p == ']') { ++p; return true; }
            while (true) {
                Value elem;
                if (!parse_value(elem, depth + 1)) return false;
                out.arr_val.push_back(std::move(elem));
                skip_ws();
                if (p >= end) { error = "Unterminated array"; return false; }
                if (*p == ']') { ++p; return true; }
                if (*p != ',') { error = "Expected ',' in array"; return false; }
                ++p;
            }
        }
        if (c == '{') {
            ++p;
            out = Value::make_object();
            skip_ws();
            if (p < end && *p == '}') { ++p; return true; }
            while (true) {
                skip_ws();
                std::string key;
                if (!parse_string(key)) return false;
                skip_ws();
                if (p >= end || *p != ':') { error = "Expected ':'"; return false; }
                ++p;
                Value val;
                if (!parse_value(val, depth + 1)) return false;
                out.obj_val[std::move(key)] = std::move(val);
                skip_ws();
                if (p >= end) { error = "Unterminated object"; return false; }
                if (*p == '}') { ++p; return true; }
                if (*p != ',') { error = "Expected ',' in object"; return false; }
                ++p;
            }
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            const char* start = p;
            char* stop = nullptr;
            double d = std::strtod(start, &stop);
            if (stop == start) { error = "Invalid number"; return false; }
            p = stop;
            out = Value::make_number(d);
            return true;
        }
        error = "Unexpected character";
        return false;
    }
};

void dump_string(const std::string& s, std::string& out) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    out.push_back('"');
}

void dump_impl(const Value& v, std::string& out, bool pretty, int indent) {
    switch (v.type) {
        case Type::Null: out += "null"; break;
        case Type::Bool: out += (v.bool_val ? "true" : "false"); break;
        case Type::Number: {
            char buf[64];
            if (std::isfinite(v.num_val) && std::floor(v.num_val) == v.num_val &&
                v.num_val >= -9007199254740992.0 && v.num_val <= 9007199254740992.0) {
                std::snprintf(buf, sizeof(buf), "%.0f", v.num_val);
            } else {
                std::snprintf(buf, sizeof(buf), "%.15g", v.num_val);
            }
            out += buf;
            break;
        }
        case Type::String:
            dump_string(v.str_val, out);
            break;
        case Type::Array: {
            out.push_back('[');
            for (size_t i = 0; i < v.arr_val.size(); ++i) {
                if (i > 0) out.push_back(',');
                if (pretty) { out.push_back('\n'); out.append(indent + 2, ' '); }
                dump_impl(v.arr_val[i], out, pretty, indent + 2);
            }
            if (pretty && !v.arr_val.empty()) { out.push_back('\n'); out.append(indent, ' '); }
            out.push_back(']');
            break;
        }
        case Type::Object: {
            out.push_back('{');
            size_t i = 0;
            for (const auto& kv : v.obj_val) {
                if (i++ > 0) out.push_back(',');
                if (pretty) { out.push_back('\n'); out.append(indent + 2, ' '); }
                dump_string(kv.first, out);
                out.push_back(':');
                if (pretty) out.push_back(' ');
                dump_impl(kv.second, out, pretty, indent + 2);
            }
            if (pretty && !v.obj_val.empty()) { out.push_back('\n'); out.append(indent, ' '); }
            out.push_back('}');
            break;
        }
    }
}

} // namespace

bool parse(const std::string& input, Value& out, std::string* err) {
    Parser parser{ input.data(), input.data() + input.size(), {} };
    if (!parser.parse_value(out)) {
        if (err) *err = parser.error;
        return false;
    }
    return true;
}

std::string dump(const Value& v, bool pretty, int indent) {
    std::string out;
    dump_impl(v, out, pretty, indent);
    return out;
}

} // namespace json_min
