// uses-cert: stamp-file GOLD 8805-DC2A-0B58-6835
/// @file
/// The words "antcap" takes besides a step.
#pragma once

#include <string_view>

namespace api::tokens {

/// Value of "antcap" that asks for the capacitor saved for the band.
inline constexpr std::string_view kAntcapSaved = "saved";

/// Value of "antcap" in /api/tuner/signal when the chip chose the capacitor.
inline constexpr std::string_view kAntcapAuto = "auto";

}  // namespace api::tokens
