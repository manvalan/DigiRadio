// uses-cert: stamp-file GOLD 74B2-AF5F-02B0-F801
/// @file
/// Member names and tokens of the app contract, taken from the legacy
/// firmware.
#pragma once

#include <string_view>

namespace api::keys {

constexpr std::string_view kStatus = "status";
constexpr std::string_view kReason = "reason";

}  // namespace api::keys

namespace api::tokens {

/// Value of "status" in an answer that reports a failure.
constexpr std::string_view kError = "error";
/// Values of "status" in the answers of success.
constexpr std::string_view kSaved = "saved";
constexpr std::string_view kPlaying = "playing";
constexpr std::string_view kRemoved = "removed";
constexpr std::string_view kReordered = "reordered";
constexpr std::string_view kTuned = "tuned";

/// Reasons of a refused request.
constexpr std::string_view kInvalidJson = "invalid_json";
constexpr std::string_view kMissingField = "missing_field";
/// Reasons of a tuner failure.
constexpr std::string_view kNotBooted = "not_booted";
constexpr std::string_view kWrongBand = "wrong_band";
constexpr std::string_view kTuneFailed = "tune_failed";
constexpr std::string_view kServiceListEmpty = "service_list_empty";
constexpr std::string_view kInvalidInput = "invalid_input";
constexpr std::string_view kHardwareFailed = "hardware_failed";
constexpr std::string_view kTunerError = "tuner_error";
/// Reasons of the other failures.
constexpr std::string_view kStoreFailed = "store_failed";
constexpr std::string_view kNotFound = "not_found";
constexpr std::string_view kTimeout = "timeout";
constexpr std::string_view kAnalogOff = "analog_off";

}  // namespace api::tokens
