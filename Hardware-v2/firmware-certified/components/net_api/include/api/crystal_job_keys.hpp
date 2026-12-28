// uses-cert: stamp-file GOLD 3B1C-BB83-4B40-93D4
/// @file
/// The members and words of the bodies of the crystal job.
#pragma once

#include <array>
#include <string_view>

namespace api::keys {

/// Members of the request.
inline constexpr std::string_view kStation = "station";
inline constexpr std::string_view kSecond = "second";
inline constexpr std::string_view kTrim = "trim";
/// Member of a point: the offset in parts per million.
inline constexpr std::string_view kPpm = "ppm";

}  // namespace api::keys

namespace api::tokens {

/// The words of the trim policies, in the order of TrimPolicy.
inline constexpr auto kTrimPolicyWords =
    std::to_array<std::string_view>({"search", "keep"});

/// The words of the states, in the order of CrystalJobState.
inline constexpr auto kCrystalJobStateWords = std::to_array<std::string_view>(
    {"idle", "running", "done", "failed", "cancelled"});

/// The words of the errors, in the order of CrystalJobError.
inline constexpr auto kCrystalJobErrorWords = std::to_array<std::string_view>(
    {"boot_failed", "tune_failed", "weak_signal", "unstable",
     "stations_disagree", "out_of_limits", "cancelled", "radio",
     "incomplete"});

/// The words of the origins, in the order of CrystalOriginView.
inline constexpr auto kCrystalOriginWords =
    std::to_array<std::string_view>({"nvs", "eeprom", "factory"});

}  // namespace api::tokens
