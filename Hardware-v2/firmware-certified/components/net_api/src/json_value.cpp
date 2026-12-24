// uses-cert: stamp-file GOLD CBD8-39AC-559E-DDA5
/// @file
/// Typed reading of the values of a parsed body.

#include "api/json_value.hpp"

#include <algorithm>
#include <charconv>
#include <system_error>

#include "json_cursor.hpp"
#include "json_scan.hpp"
#include "json_text.hpp"

namespace api {

namespace {

/// The failure of a value of another kind than the wanted one.
// uses-cert: stamp GOLD 5DD5-F417-0A21-5C26
std::unexpected<ApiError> wrongType()
{
    return std::unexpected(ApiError::WrongType);
}

/// The number a whole token writes, when the type can hold it.
template <typename Number>
// uses-cert: stamp GOLD E0FA-D01A-D753-85EC
std::expected<Number, ApiError> numberOf(std::string_view token)
{
    Number number{};
    const char *end = token.data() + token.size();
    const auto read = std::from_chars(token.data(), end, number);
    if (read.ec == std::errc::result_out_of_range) {
        return std::unexpected(ApiError::OutOfRange);
    }
    if (read.ptr != end) {
        return wrongType();
    }
    return number;
}

}  // namespace

// uses-cert: stamp GOLD A965-B68F-99DC-04D6
std::expected<std::string, ApiError> JsonValue::asText() const
{
    if (kind_ != JsonKind::Text) {
        return wrongType();
    }
    return decodeJsonText(raw_);
}

// uses-cert: stamp GOLD 4DCD-96CD-3B7B-867A
std::expected<std::int64_t, ApiError> JsonValue::asInteger() const
{
    if (kind_ != JsonKind::Number ||
        raw_.find_first_of(".eE") != std::string_view::npos) {
        return wrongType();
    }
    return numberOf<std::int64_t>(raw_);
}

// uses-cert: stamp GOLD 389A-4E3E-1776-AF7A
std::expected<double, ApiError> JsonValue::asDecimal() const
{
    if (kind_ != JsonKind::Number) {
        return wrongType();
    }
    return numberOf<double>(raw_);
}

// uses-cert: stamp GOLD 0AC1-7D36-D31A-830E
std::expected<bool, ApiError> JsonValue::asBoolean() const
{
    if (kind_ != JsonKind::True && kind_ != JsonKind::False) {
        return wrongType();
    }
    return kind_ == JsonKind::True;
}

// uses-cert: stamp GOLD 283D-6E02-9AB1-EAF4
std::expected<JsonObject, ApiError> JsonValue::asObject() const
{
    if (kind_ != JsonKind::Object) {
        return wrongType();
    }
    JsonCursor cursor(raw_);
    return scanObject(cursor, 1).transform(
        [](auto members) { return JsonObject(std::move(members)); });
}

// uses-cert: stamp GOLD 1765-BFDF-3BE1-1D06
std::expected<JsonArray, ApiError> JsonValue::asArray() const
{
    if (kind_ != JsonKind::Array) {
        return wrongType();
    }
    JsonCursor cursor(raw_);
    return scanArray(cursor, 1).transform(
        [](auto elements) { return JsonArray(std::move(elements)); });
}

// uses-cert: stamp GOLD D343-C3D5-BD71-62CB
std::expected<JsonValue, ApiError> JsonObject::find(
    std::string_view name) const
{
    const auto found =
        std::ranges::find(members_, name, &JsonMember::name);
    if (found == members_.end()) {
        return std::unexpected(ApiError::MissingField);
    }
    return found->value;
}

// uses-cert: stamp GOLD A7F4-7738-D34E-3727
std::expected<std::string, ApiError> JsonObject::text(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asText);
}

// uses-cert: stamp GOLD 8D8B-D089-1039-32BA
std::expected<std::int64_t, ApiError> JsonObject::integer(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asInteger);
}

std::expected<std::optional<std::int64_t>, ApiError>
// uses-cert: stamp GOLD FE12-9049-DD4F-72F7
JsonObject::nullableInteger(std::string_view name) const
{
    using Result = std::expected<std::optional<std::int64_t>, ApiError>;
    return find(name).and_then([](const JsonValue& value) -> Result {
        if (value.isNull()) {
            return std::nullopt;
        }
        return value.asInteger();
    });
}

// uses-cert: stamp GOLD 816F-9F22-EDBB-04D4
std::expected<double, ApiError> JsonObject::decimal(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asDecimal);
}

// uses-cert: stamp GOLD 0A7D-5716-2523-8080
std::expected<bool, ApiError> JsonObject::boolean(std::string_view name) const
{
    return find(name).and_then(&JsonValue::asBoolean);
}

// uses-cert: stamp GOLD D216-E26E-D5D4-6441
std::expected<JsonObject, ApiError> JsonObject::object(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asObject);
}

// uses-cert: stamp GOLD 4BF2-B5F6-CC12-38C0
std::expected<JsonArray, ApiError> JsonObject::array(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asArray);
}

// uses-cert: stamp GOLD CD4A-898F-6FF3-082B
std::expected<JsonValue, ApiError> JsonArray::at(std::size_t index) const
{
    if (index >= elements_.size()) {
        return std::unexpected(ApiError::MissingField);
    }
    return elements_[index];
}

// uses-cert: stamp GOLD FD3E-690A-4E12-AA62
std::expected<std::int64_t, ApiError> JsonArray::integer(
    std::size_t index) const
{
    return at(index).and_then(&JsonValue::asInteger);
}

// uses-cert: stamp GOLD 8B3D-3479-D4E1-F857
std::expected<std::string, ApiError> JsonArray::text(std::size_t index) const
{
    return at(index).and_then(&JsonValue::asText);
}

// uses-cert: stamp GOLD 889C-5346-90D5-3836
std::expected<JsonObject, ApiError> JsonArray::object(std::size_t index) const
{
    return at(index).and_then(&JsonValue::asObject);
}

}  // namespace api
