// uses-cert: stamp-file GOLD 7F03-CC55-135F-4042
/// @file
/// JSON of the system routes.

#include "api/system_codec.hpp"

#include <array>
#include <utility>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {

namespace {

/// Words of PowerState, indexed by its value.
constexpr auto kPowerWords =
    std::to_array<std::string_view>({tokens::kOn, tokens::kStandby});

/// The state a word stands for.
// uses-cert: stamp GOLD 679A-019B-47F4-6491
std::expected<PowerState, ApiError> stateOf(std::string_view word)
{
    if (word == tokens::kOn) {
        return PowerState::On;
    }
    if (word == tokens::kStandby) {
        return PowerState::Standby;
    }
    return std::unexpected(ApiError::InvalidJson);
}

}  // namespace

// uses-cert: stamp GOLD E413-F928-FFF8-7F4F
std::expected<PowerState, ApiError> parsePowerState(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(object.error());
    }
    const auto word = object->text(keys::kState);
    if (!word) {
        return std::unexpected(word.error());
    }
    return stateOf(*word);
}

// uses-cert: stamp GOLD F5B9-0BE6-420A-05FC
std::string serializePowerState(PowerState state)
{
    JsonBuilder body;
    body.addText(keys::kState, kPowerWords[std::to_underlying(state)]);
    return body.str();
}

}  // namespace api
