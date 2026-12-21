// uses-cert: stamp-file GOLD DBA3-A6BF-07BF-6E3E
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
// uses-cert: stamp GOLD E815-C8EF-A1F7-1353
std::unexpected<ApiError> wrongType()
{
    return std::unexpected(ApiError::WrongType);
}

/// The number a whole token writes, when the type can hold it.
template <typename Number>
// uses-cert: stamp GOLD 36D5-00B9-34B4-88C6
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

// uses-cert: stamp GOLD 18B5-6C99-ACBA-8000
std::expected<std::string, ApiError> JsonValue::asText() const
{
    if (kind_ != JsonKind::Text) {
        return wrongType();
    }
    return decodeJsonText(raw_);
}

// uses-cert: stamp GOLD 5BD0-FA4F-97BD-279E
std::expected<std::int64_t, ApiError> JsonValue::asInteger() const
{
    if (kind_ != JsonKind::Number ||
        raw_.find_first_of(".eE") != std::string_view::npos) {
        return wrongType();
    }
    return numberOf<std::int64_t>(raw_);
}

// uses-cert: stamp GOLD B084-9CBF-186A-A093
std::expected<double, ApiError> JsonValue::asDecimal() const
{
    if (kind_ != JsonKind::Number) {
        return wrongType();
    }
    return numberOf<double>(raw_);
}

// uses-cert: stamp GOLD 85BF-ECDE-4156-E839
std::expected<bool, ApiError> JsonValue::asBoolean() const
{
    if (kind_ != JsonKind::True && kind_ != JsonKind::False) {
        return wrongType();
    }
    return kind_ == JsonKind::True;
}

// uses-cert: stamp GOLD B277-5FBA-6760-8024
std::expected<JsonObject, ApiError> JsonValue::asObject() const
{
    if (kind_ != JsonKind::Object) {
        return wrongType();
    }
    JsonCursor cursor(raw_);
    return scanObject(cursor, 1).transform(
        [](auto members) { return JsonObject(std::move(members)); });
}

// uses-cert: stamp GOLD 85C4-A261-8938-C789
std::expected<JsonArray, ApiError> JsonValue::asArray() const
{
    if (kind_ != JsonKind::Array) {
        return wrongType();
    }
    JsonCursor cursor(raw_);
    return scanArray(cursor, 1).transform(
        [](auto elements) { return JsonArray(std::move(elements)); });
}

// uses-cert: stamp GOLD 4D87-A725-B1A5-263D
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

// uses-cert: stamp GOLD B6F1-2AE1-BE6F-3F6C
std::expected<std::string, ApiError> JsonObject::text(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asText);
}

// uses-cert: stamp GOLD 6EB7-1AAD-F883-A947
std::expected<std::int64_t, ApiError> JsonObject::integer(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asInteger);
}

// uses-cert: stamp GOLD 0045-A22A-DA4B-1C76
std::expected<double, ApiError> JsonObject::decimal(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asDecimal);
}

// uses-cert: stamp GOLD 420C-B39C-DBA5-1866
std::expected<bool, ApiError> JsonObject::boolean(std::string_view name) const
{
    return find(name).and_then(&JsonValue::asBoolean);
}

// uses-cert: stamp GOLD 1B32-2511-9B8B-9739
std::expected<JsonObject, ApiError> JsonObject::object(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asObject);
}

// uses-cert: stamp GOLD B340-3E3B-4BEA-D9A7
std::expected<JsonArray, ApiError> JsonObject::array(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asArray);
}

// uses-cert: stamp GOLD 5E76-7BD9-E7DC-E13B
std::expected<JsonValue, ApiError> JsonArray::at(std::size_t index) const
{
    if (index >= elements_.size()) {
        return std::unexpected(ApiError::MissingField);
    }
    return elements_[index];
}

// uses-cert: stamp GOLD A1BD-8E3C-B5E6-766E
std::expected<std::int64_t, ApiError> JsonArray::integer(
    std::size_t index) const
{
    return at(index).and_then(&JsonValue::asInteger);
}

// uses-cert: stamp GOLD 06B7-49F5-3C0C-F7B1
std::expected<JsonObject, ApiError> JsonArray::object(std::size_t index) const
{
    return at(index).and_then(&JsonValue::asObject);
}

}  // namespace api
