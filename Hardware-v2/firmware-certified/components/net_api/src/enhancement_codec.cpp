// uses-cert: stamp-file GOLD BF29-8C05-D7EA-2810
/// @file
/// The enhancement and beep bodies of the app contract.
#include "api/enhancement_codec.hpp"

#include <utility>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {
namespace {

/// The level of a whole number, which must be in range.
// uses-cert: stamp GOLD 0ED8-16FD-EDE9-44FE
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

// uses-cert: stamp GOLD 484F-0964-73B9-BEAB
std::expected<EnhanceLevel, ApiError> parseEnhanceLevel(std::string_view body)
{
    return JsonReader::parse(body)
        .and_then([](const JsonObject& object) {
            return object.integer(keys::kLevel);
        })
        .and_then(levelOf);
}

// uses-cert: stamp GOLD AA4B-E0F7-ED85-0258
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
