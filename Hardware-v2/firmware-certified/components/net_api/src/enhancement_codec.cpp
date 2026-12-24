// uses-cert: stamp-file GOLD B7C0-BD7C-F79D-ABF0
/// @file
/// The enhancement and beep bodies of the app contract.
#include "api/enhancement_codec.hpp"

#include <utility>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {
namespace {

/// The level of a whole number, which must be in range.
// uses-cert: stamp GOLD 7A94-DFA6-7B0D-3B52
std::expected<EnhanceLevel, ApiError> levelOf(std::int64_t number)
{
    if (!std::in_range<std::uint8_t>(number)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return EnhanceLevel::make(static_cast<std::uint8_t>(number))
        .transform_error(
            [](core::RangeError) { return ApiError::OutOfRange; });
}

}  // namespace

// uses-cert: stamp GOLD 4190-4B62-741D-496A
std::expected<EnhanceLevel, ApiError> parseEnhanceLevel(std::string_view body)
{
    return JsonReader::parse(body)
        .and_then([](const JsonObject& object) {
            return object.integer(keys::kLevel);
        })
        .and_then(levelOf);
}

// uses-cert: stamp GOLD EBA5-BE77-C155-A40B
std::expected<BeepState, ApiError> parseBeep(std::string_view body)
{
    return JsonReader::parse(body)
        .and_then([](const JsonObject& object) {
            return object.boolean(keys::kEnabled);
        })
        .transform([](bool enabled) {
            return enabled ? BeepState::On : BeepState::Off;
        });
}

}  // namespace api
