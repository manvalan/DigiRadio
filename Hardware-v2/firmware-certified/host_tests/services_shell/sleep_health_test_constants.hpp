// uses-cert: stamp-file GOLD 3A73-738A-847E-F4D5
/// @file
/// Values used by the tests of the health part of the sleep.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "svc/sleep_messages.hpp"

namespace svc_shell_test {

/// Share of the value of the part: the quota of "sleep", 50 bytes, less its
/// quoted name and the colon.
constexpr std::size_t kSleepValueRoom = 42;

/// A status in the middle of a fade out, and how it is written.
constexpr svc::SleepStatus kFading{
    svc::SleepPhase::Fading, core::Delay<core::s>{12}, 0};
constexpr char kFadingJson[] = R"({"now":"fading","left":12,"fail":0})";

/// The longest a status can be written, and more failures than are shown.
constexpr svc::SleepStatus kLongest{
    svc::SleepPhase::Silencing, core::Delay<core::s>{43200}, 1000000};
constexpr char kLongestJson[] =
    R"({"now":"silencing","left":43200,"fail":99})";

/// Every phase, in the order of the enum, with its word.
constexpr auto kPhases = std::to_array<svc::SleepPhase>(
    {svc::SleepPhase::Idle, svc::SleepPhase::Running,
     svc::SleepPhase::Fading, svc::SleepPhase::Silencing,
     svc::SleepPhase::Standby, svc::SleepPhase::Resuming});
constexpr auto kWords = std::to_array<std::string_view>(
    {"idle", "running", "fading", "silencing", "standby", "resuming"});

}  // namespace svc_shell_test
