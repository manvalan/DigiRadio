// uses-cert: stamp-file GOLD CD3A-34FF-FD92-5FD4
/// @file
/// The decision of the light sleep: the functional core of the long press.
#pragma once

#include <expected>

#include "power/sleep_types.hpp"

namespace power {

/// Whether the radio may sleep with those facts, and how. Refusals come in
/// the order of SleepRefusal; the timer of an alarm is armed only with an
/// external supply, and on the battery the timer reads the cell again.
[[nodiscard]] std::expected<SleepPlan, SleepRefusal> planSleep(
    const SleepFacts& facts) noexcept;

}  // namespace power
