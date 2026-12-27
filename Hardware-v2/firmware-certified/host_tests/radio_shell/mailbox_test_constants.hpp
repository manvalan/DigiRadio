// uses-cert: stamp-file GOLD D357-985A-BEE6-175D
/// @file
/// Values of the mailbox tests. Every value is synthetic.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_shell_test {

/// The deadline of a request, and a moment before and after it.
constexpr std::uint64_t kDeadlineMs = 100;
constexpr std::uint64_t kBeforeDeadlineMs = 99;
constexpr std::uint64_t kLaterMs = 1000;

/// Callers of the race, requests of each, and their patience.
constexpr std::size_t kCallers = 6;
constexpr std::size_t kRequestsEach = 200;
constexpr std::uint32_t kShortPatienceMs = 1;
constexpr std::uint32_t kLongPatienceMs = 20;

/// Time of one take of the radio thread, and of every slow command.
constexpr std::uint32_t kTakeWaitMs = 5;
constexpr std::uint32_t kSlowCommandMs = 2;
constexpr std::size_t kSlowEvery = 16;

/// Counters of the slideshow the task publishes.
constexpr std::uint32_t kShownSlides = 7;
constexpr std::uint32_t kDroppedGroups = 3;

}  // namespace radio_shell_test
