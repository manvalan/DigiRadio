// uses-cert: stamp-file GOLD 1ADA-82DE-E7F8-D2E9
/// @file
/// Member names of the bodies of the mixer. The names of the strips and of
/// their kinds are those of dsp::nameOf.
#pragma once

#include <string_view>

namespace api::keys {

constexpr std::string_view kListening = "listening";
constexpr std::string_view kSum = "sum";
constexpr std::string_view kInputs = "inputs";
constexpr std::string_view kOutputs = "outputs";
constexpr std::string_view kLevelInDb = "level_db";
constexpr std::string_view kMuted = "muted";
constexpr std::string_view kMute = "mute";
constexpr std::string_view kMinDb = "min_db";
constexpr std::string_view kMaxDb = "max_db";
constexpr std::string_view kMeterDb = "meter_db";

}  // namespace api::keys
