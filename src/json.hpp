#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>

// As much of JSON as the language server protocol needs.
struct Json
{
    enum class Kind
    {
        Null,
        Bool,
        Number,
        String,
        Array,
        Object
    };

    Kind kind = Kind::Null;
    bool flag = false;
    double number = 0;
    std::string text;
    std::vector<Json> items;       // of an array, or the values of an object
    std::vector<std::string> keys; // of an object, parallel to items

    Json() = default;
    Json(bool value) : kind(Kind::Bool), flag(value) {}
    Json(int value) : kind(Kind::Number), number(value) {}
    Json(std::string value) : kind(Kind::String), text(std::move(value)) {}
    Json(const char *value) : kind(Kind::String), text(value) {}

    static Json array(std::vector<Json> values = {});
    static Json object(std::vector<std::pair<std::string, Json>> members = {});

    // The member of an object, or null: a missing path reads as null all the way down.
    const Json &operator[](const std::string &key) const;
    int integer() const { return kind == Kind::Number && number >= 0 && number < 1e9 ? static_cast<int>(number) : 0; }

    std::string dump() const;
    static std::optional<Json> parse(const std::string &source);
};
