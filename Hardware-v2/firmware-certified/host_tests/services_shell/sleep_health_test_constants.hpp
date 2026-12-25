// uses-cert: stamp-file GOLD DBE1-5F30-6CD0-71E3
/// @file
/// Values used by the tests of the health part of the sleep.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "boot/health_group_constants.hpp"
#include "svc/sleep_messages.hpp"

namespace svc_shell_test {

/// The member of the part ahead of its value: quoted name and colon.
constexpr std::string_view kSleepMember = R"("sleep":)";

/// Share of the value of the part: its boot quota less that member.
constexpr std::size_t kSleepValueRoom =
    boot::kSleepPartBytes - kSleepMember.size();

/// A status in the middle of a fade out, and how it is written.
constexpr svc::SleepStatus kFading{
    svc::SleepPhase::Fading, core::Delay<core::s>{12}, 0};
constexpr char kFadingJson[] = R"({"now":"fading","left":12,"fail":0})";

/// The longest a status can be written, and more failures than are shown.
constexpr svc::SleepStatus kLongest{
    svc::SleepPhase::Resuming, core::Delay<core::s>{43200}, 1000000};
constexpr char kLongestJson[] =
    R"({"now":"resuming","left":43200,"fail":99})";

/// Every phase, in the order of the enum, with its word.
constexpr auto kPhases = std::to_array<svc::SleepPhase>(
    {svc::SleepPhase::Idle, svc::SleepPhase::Running,
     svc::SleepPhase::Fading, svc::SleepPhase::Resuming});
constexpr auto kWords = std::to_array<std::string_view>(
    {"idle", "running", "fading", "resuming"});

}  // namespace svc_shell_test
