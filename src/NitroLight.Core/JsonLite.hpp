#pragma once

#include <string>
#include <vector>
#include <map>
#include <variant>
#include <memory>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <stdexcept>

namespace NitroLight::Core::JsonLite {

class JsonValue {
public:
    enum class Type {
        Null,
        Bool,
        Int,
        UInt,
        Double,
        String,
        Array,
        Object
    };

    JsonValue() : type_(Type::Null) {}
    JsonValue(std::nullptr_t) : type_(Type::Null) {}
    JsonValue(bool v) : type_(Type::Bool), value_(v) {}
    JsonValue(int v) : type_(Type::Int), value_(v) {}
    JsonValue(unsigned int v) : type_(Type::UInt), value_(v) {}
    JsonValue(double v) : type_(Type::Double), value_(v) {}
    JsonValue(const std::string& v) : type_(Type::String), value_(v) {}
    JsonValue(const char* v) : type_(Type::String), value_(v) {}
    JsonValue(const std::vector<JsonValue>& v) : type_(Type::Array), value_(v) {}
    JsonValue(const std::map<std::string, JsonValue>& v) : type_(Type::Object), value_(v) {}
    JsonValue(Type t) : type_(t) {
        switch (t) {
            case Type::Array: value_ = std::vector<JsonValue>(); break;
            case Type::Object: value_ = std::map<std::string, JsonValue>(); break;
            default: value_ = std::monostate{}; break;
        }
    }

    Type GetType() const { return type_; }

    bool IsNull() const { return type_ == Type::Null; }
    bool IsBool() const { return type_ == Type::Bool; }
    bool IsInt() const { return type_ == Type::Int; }
    bool IsUInt() const { return type_ == Type::UInt; }
    bool IsDouble() const { return type_ == Type::Double; }
    bool IsNumber() const { return IsInt() || IsUInt() || IsDouble(); }
    bool IsString() const { return type_ == Type::String; }
    bool IsArray() const { return type_ == Type::Array; }
    bool IsObject() const { return type_ == Type::Object; }

    bool AsBool() const { return std::get<bool>(value_); }
    int AsInt() const {
        if (type_ == Type::Int) return std::get<int>(value_);
        if (type_ == Type::UInt) return static_cast<int>(std::get<unsigned int>(value_));
        if (type_ == Type::Double) return static_cast<int>(std::get<double>(value_));
        return 0;
    }
    unsigned int AsUInt() const {
        if (type_ == Type::UInt) return std::get<unsigned int>(value_);
        if (type_ == Type::Int) return static_cast<unsigned int>(std::get<int>(value_));
        if (type_ == Type::Double) return static_cast<unsigned int>(std::get<double>(value_));
        return 0;
    }
    double AsDouble() const {
        if (type_ == Type::Double) return std::get<double>(value_);
        if (type_ == Type::Int) return std::get<int>(value_);
        if (type_ == Type::UInt) return std::get<unsigned int>(value_);
        return 0.0;
    }
    const std::string& AsString() const { return std::get<std::string>(value_); }
    const std::vector<JsonValue>& AsArray() const { return std::get<std::vector<JsonValue>>(value_); }
    const std::map<std::string, JsonValue>& AsObject() const { return std::get<std::map<std::string, JsonValue>>(value_); }
    std::vector<JsonValue>& AsArray() { return std::get<std::vector<JsonValue>>(value_); }
    std::map<std::string, JsonValue>& AsObject() { return std::get<std::map<std::string, JsonValue>>(value_); }

    JsonValue& operator[](size_t index) {
        if (type_ != Type::Array) { type_ = Type::Array; value_ = std::vector<JsonValue>(); }
        auto& arr = std::get<std::vector<JsonValue>>(value_);
        if (index >= arr.size()) arr.resize(index + 1);
        return arr[index];
    }

    const JsonValue& operator[](size_t index) const {
        static JsonValue nullValue;
        if (type_ != Type::Array) return nullValue;
        const auto& arr = std::get<std::vector<JsonValue>>(value_);
        if (index >= arr.size()) return nullValue;
        return arr[index];
    }

    JsonValue& operator[](const std::string& key) {
        if (type_ != Type::Object) { type_ = Type::Object; value_ = std::map<std::string, JsonValue>(); }
        return std::get<std::map<std::string, JsonValue>>(value_)[key];
    }

    const JsonValue& operator[](const std::string& key) const {
        static JsonValue nullValue;
        if (type_ != Type::Object) return nullValue;
        const auto& obj = std::get<std::map<std::string, JsonValue>>(value_);
        auto it = obj.find(key);
        if (it == obj.end()) return nullValue;
        return it->second;
    }

    const JsonValue* Find(const std::string& key) const {
        if (type_ != Type::Object) return nullptr;
        auto it = std::get<std::map<std::string, JsonValue>>(value_).find(key);
        return it != std::get<std::map<std::string, JsonValue>>(value_).end() ? &it->second : nullptr;
    }

    JsonValue* Find(const std::string& key) {
        if (type_ != Type::Object) return nullptr;
        auto it = std::get<std::map<std::string, JsonValue>>(value_).find(key);
        return it != std::get<std::map<std::string, JsonValue>>(value_).end() ? &it->second : nullptr;
    }

    bool HasKey(const std::string& key) const {
        if (type_ != Type::Object) return false;
        const auto& obj = std::get<std::map<std::string, JsonValue>>(value_);
        return obj.find(key) != obj.end();
    }

    template<typename T>
    T Get(const std::string& key, T defaultValue) const {
        if (auto* v = Find(key)) {
            if constexpr (std::is_same_v<T, bool>) return v->AsBool();
            else if constexpr (std::is_same_v<T, int>) return v->AsInt();
            else if constexpr (std::is_same_v<T, unsigned int>) return v->AsUInt();
            else if constexpr (std::is_same_v<T, double>) return v->AsDouble();
            else if constexpr (std::is_same_v<T, float>) return static_cast<float>(v->AsDouble());
            else if constexpr (std::is_same_v<T, std::string>) return v->AsString();
        }
        return defaultValue;
    }

    void Append(const JsonValue& val) {
        if (type_ != Type::Array) { type_ = Type::Array; value_ = std::vector<JsonValue>(); }
        std::get<std::vector<JsonValue>>(value_).push_back(val);
    }

    std::string ToString(bool pretty = false, int indent = 0) const;

private:
    Type type_;
    std::variant<
        std::monostate,
        bool,
        int,
        unsigned int,
        double,
        std::string,
        std::vector<JsonValue>,
        std::map<std::string, JsonValue>
    > value_;
};

inline std::string JsonValue::ToString(bool pretty, int indent) const {
    std::ostringstream oss;
    std::string ind(indent, ' ');
    std::string ind2(indent + 2, ' ');

    switch (type_) {
        case Type::Null: oss << "null"; break;
        case Type::Bool: oss << (AsBool() ? "true" : "false"); break;
        case Type::Int: oss << AsInt(); break;
        case Type::UInt: oss << AsUInt(); break;
        case Type::Double: oss << std::setprecision(10) << AsDouble(); break;
        case Type::String: {
            oss << '"';
            for (char c : AsString()) {
                switch (c) {
                    case '"': oss << "\\\""; break;
                    case '\\': oss << "\\\\"; break;
                    case '\b': oss << "\\b"; break;
                    case '\f': oss << "\\f"; break;
                    case '\n': oss << "\\n"; break;
                    case '\r': oss << "\\r"; break;
                    case '\t': oss << "\\t"; break;
                    default:
                        if (static_cast<unsigned char>(c) < 32) {
                            oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                        } else {
                            oss << c;
                        }
                }
            }
            oss << '"';
            break;
        }
        case Type::Array: {
            const auto& arr = AsArray();
            if (pretty) {
                oss << "[\n";
                for (size_t i = 0; i < arr.size(); ++i) {
                    oss << ind2 << arr[i].ToString(pretty, indent + 2);
                    if (i + 1 < arr.size()) oss << ",";
                    oss << "\n";
                }
                oss << ind << "]";
            } else {
                oss << "[";
                for (size_t i = 0; i < arr.size(); ++i) {
                    oss << arr[i].ToString(false, 0);
                    if (i + 1 < arr.size()) oss << ",";
                }
                oss << "]";
            }
            break;
        }
        case Type::Object: {
            const auto& obj = AsObject();
            if (pretty) {
                oss << "{\n";
                size_t i = 0;
                for (const auto& [k, v] : obj) {
                    oss << ind2 << '"' << k << "\": " << v.ToString(pretty, indent + 2);
                    if (i + 1 < obj.size()) oss << ",";
                    oss << "\n";
                    ++i;
                }
                oss << ind << "}";
            } else {
                oss << "{";
                size_t i = 0;
                for (const auto& [k, v] : obj) {
                    oss << '"' << k << "\":" << v.ToString(false, 0);
                    if (i + 1 < obj.size()) oss << ",";
                    ++i;
                }
                oss << "}";
            }
            break;
        }
    }
    return oss.str();
}

class JsonParser {
public:
    static JsonValue Parse(const std::string& str) {
        JsonParser parser(str);
        return parser.ParseValue();
    }

    static bool ParseFromStream(std::istream& is, JsonValue& out, std::string& error) {
        std::stringstream buffer;
        buffer << is.rdbuf();
        try {
            out = Parse(buffer.str());
            return true;
        } catch (const std::exception& e) {
            error = e.what();
            return false;
        }
    }

private:
    std::string str_;
    size_t pos_ = 0;

    JsonParser(const std::string& str) : str_(str) {}

    void SkipWhitespace() {
        while (pos_ < str_.size() && std::isspace(static_cast<unsigned char>(str_[pos_]))) ++pos_;
    }

    char Peek() const {
        return pos_ < str_.size() ? str_[pos_] : '\0';
    }

    char Get() {
        return pos_ < str_.size() ? str_[pos_++] : '\0';
    }

    bool Match(char c) {
        SkipWhitespace();
        if (Peek() == c) { ++pos_; return true; }
        return false;
    }

    void Expect(char c) {
        SkipWhitespace();
        if (Peek() != c) throw std::runtime_error("Expected '" + std::string(1, c) + "'");
        ++pos_;
    }

    JsonValue ParseValue() {
        SkipWhitespace();
        char c = Peek();
        if (c == 'n') return ParseNull();
        if (c == 't' || c == 'f') return ParseBool();
        if (c == '"') return ParseString();
        if (c == '[') return ParseArray();
        if (c == '{') return ParseObject();
        if (c == '-' || (c >= '0' && c <= '9')) return ParseNumber();
        throw std::runtime_error("Unexpected character: " + std::string(1, c));
    }

    JsonValue ParseNull() {
        Expect('n'); Expect('u'); Expect('l'); Expect('l');
        return JsonValue(nullptr);
    }

    JsonValue ParseBool() {
        if (Peek() == 't') {
            Expect('t'); Expect('r'); Expect('u'); Expect('e');
            return JsonValue(true);
        } else {
            Expect('f'); Expect('a'); Expect('l'); Expect('s'); Expect('e');
            return JsonValue(false);
        }
    }

    JsonValue ParseNumber() {
        size_t start = pos_;
        bool hasDot = false;
        if (Peek() == '-') Get();
        while (pos_ < str_.size()) {
            char c = Peek();
            if (c >= '0' && c <= '9') Get();
            else if (c == '.' && !hasDot) { hasDot = true; Get(); }
            else if (c == 'e' || c == 'E') { Get(); if (Peek() == '+' || Peek() == '-') Get(); }
            else break;
        }
        std::string numStr = str_.substr(start, pos_ - start);
        if (hasDot) {
            return JsonValue(std::stod(numStr));
        } else {
            try {
                long long val = std::stoll(numStr);
                if (val >= INT_MIN && val <= INT_MAX) {
                    return JsonValue(static_cast<int>(val));
                } else if (val >= 0 && val <= UINT_MAX) {
                    return JsonValue(static_cast<unsigned int>(val));
                } else {
                    return JsonValue(std::stod(numStr));
                }
            } catch (...) {
                return JsonValue(std::stod(numStr));
            }
        }
    }

    JsonValue ParseString() {
        Expect('"');
        std::string result;
        while (pos_ < str_.size()) {
            char c = Get();
            if (c == '"') break;
            if (c == '\\') {
                char esc = Get();
                switch (esc) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    case 'b': result += '\b'; break;
                    case 'f': result += '\f'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    case 'u': {
                        // Unicode escape - simplified
                        std::string hex = str_.substr(pos_, 4);
                        pos_ += 4;
                        int code = std::stoi(hex, nullptr, 16);
                        if (code < 128) result += static_cast<char>(code);
                        else if (code < 2048) { result += static_cast<char>(0xC0 | (code >> 6)); result += static_cast<char>(0x80 | (code & 0x3F)); }
                        else { result += static_cast<char>(0xE0 | (code >> 12)); result += static_cast<char>(0x80 | ((code >> 6) & 0x3F)); result += static_cast<char>(0x80 | (code & 0x3F)); }
                        break;
                    }
                    default: result += esc; break;
                }
            } else {
                result += c;
            }
        }
        return JsonValue(result);
    }

    JsonValue ParseArray() {
        Expect('[');
        JsonValue arr(JsonValue::Type::Array);
        std::vector<JsonValue>& vec = arr.AsArray();
        SkipWhitespace();
        if (Peek() == ']') { Get(); return arr; }
        while (true) {
            vec.push_back(ParseValue());
            SkipWhitespace();
            if (Match(']')) break;
            Expect(',');
        }
        return arr;
    }

    JsonValue ParseObject() {
        Expect('{');
        JsonValue obj(JsonValue::Type::Object);
        std::map<std::string, JsonValue>& map = obj.AsObject();
        SkipWhitespace();
        if (Peek() == '}') { Get(); return obj; }
        while (true) {
            SkipWhitespace();
            Expect('"');
            std::string key;
            while (pos_ < str_.size() && Peek() != '"') key += Get();
            Expect('"');
            Expect(':');
            map[key] = ParseValue();
            SkipWhitespace();
            if (Match('}')) break;
            Expect(',');
        }
        return obj;
    }
};

} // namespace NitroLight::Core::JsonLite