// uses-cert: stamp-file GOLD C118-1775-BE20-9BC3
/// @file
/// JSON of the clock routes.
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "svc/clock_view.hpp"

namespace api {

/// What GET /api/clock tells: the time is absent until the clock has it.
// uses-cert: stamp GOLD 5CE8-057D-8488-BF4F
struct ClockReport {
    /// State, source and age of the clock.
    svc::ClockStatus status;
    /// The instant in UTC.
    std::optional<svc::UtcTime> utc;
    /// The same instant in Rome.
    std::optional<svc::LocalTime> local;
};

/// {"state":…,"source":…,"age_s":…,"utc":…,"local":{…}}, null for what is
/// not known.
[[nodiscard]] std::string serializeClock(const ClockReport& report);

/// The instant of {"utc":N}: whole seconds from 1970 up to the last one the
/// device holds.
[[nodiscard]] std::expected<svc::UtcTime, ApiError> parseClockSet(
    std::string_view body);

}  // namespace api
