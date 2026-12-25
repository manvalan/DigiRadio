// uses-cert: stamp-file GOLD 0222-1F84-E9AE-3B79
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
// uses-cert: stamp GOLD 0040-ACE0-0436-63E7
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

// uses-cert: stamp GOLD 065E-789A-3C28-D81F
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

// uses-cert: stamp GOLD 081A-1C34-6C4B-05FF
std::string serializeSleepState(core::Delay<core::s> left,
                                core::Delay<svc::minute> chosen)
{
    JsonBuilder body;
    body.addBool(keys::kActive, JsonBool{left > core::Delay<core::s>{0}});
    body.addSigned(keys::kSecondsLeft, left.value());
    body.addSigned(keys::kMinutes, chosen.value());
    return body.str();
}

}  // namespace api
