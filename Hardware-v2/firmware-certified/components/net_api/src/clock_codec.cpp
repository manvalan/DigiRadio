// uses-cert: stamp-file GOLD E104-7331-CDE2-E0A2
/// @file
/// JSON of the clock routes.

#include "api/clock_codec.hpp"

#include <cstddef>
#include <cstdint>

#include "api/clock_words.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "svc/clock_constants.hpp"

namespace api {

namespace {

/// The source and the age of the last sample, null without one.
// uses-cert: stamp GOLD EA9C-229A-92F0-D644
void addOrigin(JsonBuilder& body, const svc::ClockStatus& status)
{
    if (status.source) {
        body.addText(keys::kSource, kClockSourceNames[static_cast<std::size_t>(
                                        *status.source)]);
    } else {
        body.addNull(keys::kSource);
    }
    if (status.age) {
        body.addSigned(keys::kAgeSeconds, status.age->value());
    } else {
        body.addNull(keys::kAgeSeconds);
    }
}

/// The weekday (Monday is 0), hour and minute in Rome.
// uses-cert: stamp GOLD 474A-0E0E-2BCE-B268
void addLocal(JsonBuilder& body, const std::optional<svc::LocalTime>& local)
{
    if (!local) {
        body.addNull(keys::kLocal);
        return;
    }
    JsonBuilder time;
    time.addUnsigned(keys::kWeekday,
                     static_cast<std::uint64_t>(local->weekday));
    time.addSigned(keys::kHour, local->hour.value());
    time.addSigned(keys::kMinute, local->minute.value());
    body.addObject(keys::kLocal, time);
}

}  // namespace

// uses-cert: stamp GOLD A560-EF35-B88E-422B
std::string serializeClock(const ClockReport& report)
{
    JsonBuilder body;
    body.addText(keys::kState, kClockStateNames[static_cast<std::size_t>(
                                   report.status.state)]);
    addOrigin(body, report.status);
    if (report.utc) {
        body.addSigned(keys::kUtc, report.utc->fromOrigin().value());
    } else {
        body.addNull(keys::kUtc);
    }
    addLocal(body, report.local);
    return body.str();
}

// uses-cert: stamp GOLD 20F7-0E0D-C415-D109
std::expected<svc::UtcTime, ApiError> parseClockSet(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(object.error());
    }
    const auto seconds = object->integer(keys::kUtc);
    if (!seconds) {
        return std::unexpected(seconds.error());
    }
    const svc::UtcTime utc{core::Delay<core::s>{*seconds}};
    if (*seconds < 0 || utc > svc::kMaxPlausibleUtc) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return utc;
}

}  // namespace api
