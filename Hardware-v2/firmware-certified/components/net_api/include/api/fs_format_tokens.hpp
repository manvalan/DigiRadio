// uses-cert: stamp-file GOLD C251-BB5E-7357-1244
/// @file
/// Reasons only the format route of the filesystem answers.
#pragma once

#include <string_view>

namespace api::tokens {

/// A format refused because the volume is mounted.
inline constexpr std::string_view kVolumeMounted = "volume_mounted";
/// A format refused because one is asked for or running.
inline constexpr std::string_view kAlreadyRunning = "already_running";

}  // namespace api::tokens
