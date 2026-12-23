// uses-cert: stamp-file GOLD 3769-9CF9-A1F8-EB1D
/// @file
/// The values of a JSON body, seen as views on its text.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "api/api_error.hpp"

namespace api {

/// What a JSON value is.
enum class JsonKind { Text, Number, True, False, Null, Object, Array };

class JsonObject;
class JsonArray;

/// One value of a body. It views the text of the body, so it lives no
/// longer than that text.
// uses-cert: stamp GOLD 513B-E4A8-7190-1973
class JsonValue {
public:
    /// Value of a kind; for a text the view excludes the quotes.
        // uses-cert: stamp GOLD 8C63-7341-3D34-E327
        JsonValue(JsonKind kind, std::string_view raw) : kind_(kind), raw_(raw)
    {
    }

    /// The decoded text. WrongType for another kind.
    [[nodiscard]] std::expected<std::string, ApiError> asText() const;

    /// The whole number. WrongType for another kind or a number written
    /// with a fraction or exponent; OutOfRange beyond 64 bits.
    [[nodiscard]] std::expected<std::int64_t, ApiError> asInteger() const;

    /// The number. WrongType for another kind; OutOfRange beyond double.
    [[nodiscard]] std::expected<double, ApiError> asDecimal() const;

    /// The flag. WrongType for another kind.
    [[nodiscard]] std::expected<bool, ApiError> asBoolean() const;

    /// Whether it is the literal null.
    // uses-cert: stamp GOLD F6F3-CB8A-4D39-2989
    [[nodiscard]] bool isNull() const { return kind_ == JsonKind::Null; }

    /// The nested object. WrongType for another kind.
    [[nodiscard]] std::expected<JsonObject, ApiError> asObject() const;

    /// The list. WrongType for another kind.
    [[nodiscard]] std::expected<JsonArray, ApiError> asArray() const;

private:
    JsonKind kind_;
    std::string_view raw_;
};

/// One member of an object.
// uses-cert: stamp GOLD 1CF3-660B-DE53-25FD
struct JsonMember {
    /// Name of the member, with its escapes decoded.
    std::string name;
    /// Value of the member.
    JsonValue value;
};

/// An object of a body: its members, whose names are all different.
// uses-cert: stamp GOLD 1A9A-8025-EF78-7FDB
class JsonObject {
public:
    /// Object with the members that were read.
        // uses-cert: stamp GOLD E597-CBCC-2B8F-39B1
        explicit JsonObject(std::vector<JsonMember> members)
        : members_(std::move(members))
    {
    }

    /// The decoded text of a member. MissingField when it is absent.
    [[nodiscard]] std::expected<std::string, ApiError> text(
        std::string_view name) const;

    /// The whole number of a member; see JsonValue::asInteger.
    [[nodiscard]] std::expected<std::int64_t, ApiError> integer(
        std::string_view name) const;

    /// The whole number of a member, or nothing when it is null.
    [[nodiscard]] std::expected<std::optional<std::int64_t>, ApiError>
    nullableInteger(std::string_view name) const;

    /// The number of a member; see JsonValue::asDecimal.
    [[nodiscard]] std::expected<double, ApiError> decimal(
        std::string_view name) const;

    /// The flag of a member.
    [[nodiscard]] std::expected<bool, ApiError> boolean(
        std::string_view name) const;

    /// The object nested in a member.
    [[nodiscard]] std::expected<JsonObject, ApiError> object(
        std::string_view name) const;

    /// The list of a member.
    [[nodiscard]] std::expected<JsonArray, ApiError> array(
        std::string_view name) const;

private:
    /// The value of a member, or MissingField.
    [[nodiscard]] std::expected<JsonValue, ApiError> find(
        std::string_view name) const;

    std::vector<JsonMember> members_;
};

/// A list of a body. It views the text of the body, like its values.
// uses-cert: stamp GOLD 7782-C6F6-A644-32ED
class JsonArray {
public:
    /// List with the elements that were read.
    // uses-cert: stamp GOLD 6F70-15A3-EB23-7070
    explicit JsonArray(std::vector<JsonValue> elements)
        : elements_(std::move(elements))
    {
    }

    /// How many elements the list has.
    // uses-cert: stamp GOLD A8A4-33DA-17AD-33B6
    [[nodiscard]] std::size_t size() const { return elements_.size(); }

    /// The whole number at a position. MissingField past the end.
    [[nodiscard]] std::expected<std::int64_t, ApiError> integer(
        std::size_t index) const;

    /// The decoded text at a position. MissingField past the end.
    [[nodiscard]] std::expected<std::string, ApiError> text(
        std::size_t index) const;

    /// The object at a position. MissingField past the end.
    [[nodiscard]] std::expected<JsonObject, ApiError> object(
        std::size_t index) const;

private:
    /// The element at a position, or MissingField.
    [[nodiscard]] std::expected<JsonValue, ApiError> at(
        std::size_t index) const;

    std::vector<JsonValue> elements_;
};

}  // namespace api
