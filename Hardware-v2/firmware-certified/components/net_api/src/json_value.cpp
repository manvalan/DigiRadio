// uses-cert: stamp-file GOLD 3DB2-7DC7-8191-6300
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

// uses-cert: stamp GOLD 93F8-72F7-8147-5B72
std::expected<std::string, ApiError> JsonValue::asText() const
{
    if (kind_ != JsonKind::Text) {
        return wrongType();
    }
    return decodeJsonText(raw_);
}

// uses-cert: stamp GOLD 77E6-CF24-56CB-68C5
std::expected<std::int64_t, ApiError> JsonValue::asInteger() const
{
    if (kind_ != JsonKind::Number ||
        raw_.find_first_of(".eE") != std::string_view::npos) {
        return wrongType();
    }
    return numberOf<std::int64_t>(raw_);
}

// uses-cert: stamp GOLD F795-0CC2-9707-8A03
std::expected<double, ApiError> JsonValue::asDecimal() const
{
    if (kind_ != JsonKind::Number) {
        return wrongType();
    }
    return numberOf<double>(raw_);
}

// uses-cert: stamp GOLD 928C-3219-35DE-95D8
std::expected<bool, ApiError> JsonValue::asBoolean() const
{
    if (kind_ != JsonKind::True && kind_ != JsonKind::False) {
        return wrongType();
    }
    return kind_ == JsonKind::True;
}

// uses-cert: stamp GOLD D57A-0379-EB83-BB54
std::expected<JsonObject, ApiError> JsonValue::asObject() const
{
    if (kind_ != JsonKind::Object) {
        return wrongType();
    }
    JsonCursor cursor(raw_);
    return scanObject(cursor, 1).transform(
        [](auto members) { return JsonObject(std::move(members)); });
}

// uses-cert: stamp GOLD BD88-70A6-1AC4-466B
std::expected<JsonArray, ApiError> JsonValue::asArray() const
{
    if (kind_ != JsonKind::Array) {
        return wrongType();
    }
    JsonCursor cursor(raw_);
    return scanArray(cursor, 1).transform(
        [](auto elements) { return JsonArray(std::move(elements)); });
}

// uses-cert: stamp GOLD 0ED5-9F98-BC6D-1BEF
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

// uses-cert: stamp GOLD E985-6116-9060-C932
std::expected<std::string, ApiError> JsonObject::text(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asText);
}

// uses-cert: stamp GOLD 77C2-34DA-1AA9-F053
std::expected<std::int64_t, ApiError> JsonObject::integer(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asInteger);
}

std::expected<std::optional<std::int64_t>, ApiError>
// uses-cert: stamp GOLD AB96-9435-5ECE-8179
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

// uses-cert: stamp GOLD 83C9-64B6-6598-4823
std::expected<double, ApiError> JsonObject::decimal(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asDecimal);
}

// uses-cert: stamp GOLD 2881-0299-32F2-E4CD
std::expected<bool, ApiError> JsonObject::boolean(std::string_view name) const
{
    return find(name).and_then(&JsonValue::asBoolean);
}

// uses-cert: stamp GOLD 1F54-41DD-A045-F259
std::expected<JsonObject, ApiError> JsonObject::object(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asObject);
}

// uses-cert: stamp GOLD 1414-3611-A891-A27A
std::expected<JsonArray, ApiError> JsonObject::array(
    std::string_view name) const
{
    return find(name).and_then(&JsonValue::asArray);
}

// uses-cert: stamp GOLD 80CE-3576-A15A-A776
std::expected<JsonValue, ApiError> JsonArray::at(std::size_t index) const
{
    if (index >= elements_.size()) {
        return std::unexpected(ApiError::MissingField);
    }
    return elements_[index];
}

// uses-cert: stamp GOLD BD9E-545A-1CE8-CDC7
std::expected<std::int64_t, ApiError> JsonArray::integer(
    std::size_t index) const
{
    return at(index).and_then(&JsonValue::asInteger);
}

// uses-cert: stamp GOLD A4EC-1D3E-1507-9306
std::expected<std::string, ApiError> JsonArray::text(std::size_t index) const
{
    return at(index).and_then(&JsonValue::asText);
}

// uses-cert: stamp GOLD 9B8E-0AF5-E1AB-5EC6
std::expected<JsonObject, ApiError> JsonArray::object(std::size_t index) const
{
    return at(index).and_then(&JsonValue::asObject);
}

}  // namespace api
