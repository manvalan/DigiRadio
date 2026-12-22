// uses-cert: stamp-file GOLD AA23-7888-5A79-CED0
/// @file
/// What is asked of a sleep and what it says about itself.
#pragma once

#include <cstddef>
#include <cstdint>
#include <variant>

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "svc/sleep_timer.hpp"

namespace svc {

/// Start, or restart, a sleep of that length.
// uses-cert: stamp GOLD 53B0-CEDE-D0B4-397F
struct SleepStart {
    SleepMinutes minutes;

    /// Same length.
    bool operator==(const SleepStart&) const = default;
};

/// The listener gives the sleep up.
// uses-cert: stamp GOLD 2ABD-0F6F-A631-3378
struct SleepCancel {
    /// There is only one.
    bool operator==(const SleepCancel&) const = default;
};

/// The listener asks for sound again.
// uses-cert: stamp GOLD 0003-1CCE-6686-58CD
struct SleepWake {
    /// There is only one.
    bool operator==(const SleepWake&) const = default;
};

/// An alarm takes the output over: the sleep steps aside.
// uses-cert: stamp GOLD 3B05-182E-F98A-98F3
struct SleepYield {
    /// There is only one.
    bool operator==(const SleepYield&) const = default;
};

/// One request to the sleep.
using SleepRequest =
    std::variant<SleepStart, SleepCancel, SleepWake, SleepYield>;

/// Where the sleep is.
enum class SleepPhase : std::uint8_t {
    Idle,
    Running,
    Fading,
    Silencing,
    Standby,
    Resuming,
};

/// What the sleep is doing.
// uses-cert: stamp GOLD 9F92-BD0F-D24B-DC80
struct SleepStatus {
    SleepPhase phase{SleepPhase::Idle};
    /// Time left, rounded up.
    core::Delay<core::s> remaining{0};
    /// Commands that failed since the start of the radio.
    std::size_t failures{0};

    /// Equal when all are equal.
    bool operator==(const SleepStatus&) const = default;
};

/// Why a request was refused.
enum class SleepRequestError : std::uint8_t { AnalogOff };

}  // namespace svc
