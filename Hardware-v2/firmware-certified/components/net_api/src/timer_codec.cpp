// uses-cert: stamp-file GOLD 34C8-6EF3-4E75-D7AC
/// @file
/// JSON of the timer routes.

#include "api/timer_codec.hpp"

#include <cstdint>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {

namespace {

/// The request that a whole number of minutes stands for.
// uses-cert: stamp GOLD 5EB1-7D8F-0EC7-A80B
std::expected<svc::SleepRequest, ApiError> requestOfMinutes(
    std::int64_t minutes)
{
    if (minutes == 0) {
        return svc::SleepCancel{};
    }
    const auto length =
        svc::SleepMinutes::make(core::Delay<svc::minute>{minutes});
    if (!length) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return svc::SleepStart{*length};
}

}  // namespace

// uses-cert: stamp GOLD 640B-6059-10A8-347C
std::expected<svc::SleepRequest, ApiError> parseSleepRequest(
    std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(object.error());
    }
    const auto minutes = object->integer(keys::kMinutes);
    if (!minutes) {
        return std::unexpected(minutes.error());
    }
    return requestOfMinutes(*minutes);
}

// uses-cert: stamp GOLD 3F0B-FA1D-9B0B-D11C
std::string serializeSleepState(core::Delay<core::s> left)
{
    JsonBuilder body;
    body.addBool(keys::kActive, JsonBool{left > core::Delay<core::s>{0}});
    body.addSigned(keys::kSecondsLeft, left.value());
    return body.str();
}

}  // namespace api
