// uses-cert: stamp-file GOLD CF92-D14C-012A-6A8A
/// @file
/// Member names, words and limits of the alarm table of the app (v1),
/// besides those json_keys.hpp already has.
#pragma once

#include <limits>
#include <string_view>

#include "api/api_constants.hpp"

namespace api {

namespace alarm_keys {

/// Version of the table: the GET gives it, a PUT may name it.
constexpr std::string_view kRevision = "revision";
/// The alarm that fires first, and its members.
constexpr std::string_view kNext = "next";
constexpr std::string_view kInMinutes = "in_min";
/// Members of a row.
constexpr std::string_view kAction = "action";
constexpr std::string_view kDays = "days";
constexpr std::string_view kPreset = "preset";
constexpr std::string_view kVolumeDb = "volume_db";
constexpr std::string_view kDurationMin = "duration_min";
constexpr std::string_view kFadeInS = "fade_in_s";
/// Values of "source": a saved station, or a web radio.
constexpr std::string_view kSourcePreset = "preset";
constexpr std::string_view kSourceWeb = "web";

}  // namespace alarm_keys

namespace alarm_tokens {

/// A row the radio cannot take, or a body that is not a table.
constexpr std::string_view kInvalidAlarms = "invalid_alarms";
/// The table changed since the revision the PUT names.
constexpr std::string_view kAlarmsChanged = "alarms_changed";
/// The station list is not loaded, so no preset can be resolved.
constexpr std::string_view kStationsNotLoaded = "stations_not_loaded";

}  // namespace alarm_tokens

/// Volumes in dB a row may have: the contract of the app, narrower than
/// what the radio plays.
constexpr DecimalRange kAlarmVolumeDbRange{-60, 12};

/// Steps of the volume in one dB: half decibels.
constexpr double kAlarmVolumeStepsPerDb = 2;

/// Volume, duration and fade-in of a row that does not give them.
constexpr double kAlarmDefaultVolumeDb = -20;
constexpr int kAlarmDefaultDurationMin = 0;
constexpr int kAlarmDefaultFadeInS = 30;

/// Whole numbers of a row, which the alarm types then check.
constexpr IntegerRange kAlarmNumberRange{std::numeric_limits<int>::min(),
                                         std::numeric_limits<int>::max()};

/// Presets a row may name, which the station list then checks.
constexpr IntegerRange kAlarmPresetRange{0, std::numeric_limits<int>::max()};

}  // namespace api
