#pragma once

#include <string>
#include <vector>
#include <map>
#include <cstdint>

namespace json_min {

enum class Type {
    Null,
    Bool,
    Number,
    String,
    Array,
    Object
};

struct Value {
    Type type = Type::Null;
    bool bool_val = false;
    double num_val = 0.0;
    std::string str_val;
    std::vector<Value> arr_val;
    std::map<std::string, Value> obj_val;

    static Value make_null() { return Value{}; }
    static Value make_bool(bool b) { Value v; v.type = Type::Bool; v.bool_val = b; return v; }
    static Value make_number(double n) { Value v; v.type = Type::Number; v.num_val = n; return v; }
    static Value make_string(std::string s) { Value v; v.type = Type::String; v.str_val = std::move(s); return v; }
    static Value make_array() { Value v; v.type = Type::Array; return v; }
    static Value make_object() { Value v; v.type = Type::Object; return v; }

    bool is_null() const { return type == Type::Null; }
    bool is_bool() const { return type == Type::Bool; }
    bool is_number() const { return type == Type::Number; }
    bool is_string() const { return type == Type::String; }
    bool is_array() const { return type == Type::Array; }
    bool is_object() const { return type == Type::Object; }

    const Value* find(const std::string& key) const {
        if (type != Type::Object) return nullptr;
        auto it = obj_val.find(key);
        return (it != obj_val.end()) ? &it->second : nullptr;
    }

    std::string get_string(const std::string& key, const std::string& def = "") const {
        const Value* v = find(key);
        return (v && v->is_string()) ? v->str_val : def;
    }

    int64_t get_int(const std::string& key, int64_t def = 0) const {
        const Value* v = find(key);
        return (v && v->is_number()) ? static_cast<int64_t>(v->num_val) : def;
    }

    bool get_bool(const std::string& key, bool def = false) const {
        const Value* v = find(key);
        return (v && v->is_bool()) ? v->bool_val : def;
    }
};

bool parse(const std::string& input, Value& out, std::string* err = nullptr);
std::string dump(const Value& v, bool pretty = false, int indent = 0);

} // namespace json_min
