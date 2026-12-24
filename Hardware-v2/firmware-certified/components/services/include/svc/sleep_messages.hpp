// uses-cert: stamp-file GOLD DD92-E2FF-8DF8-4EA7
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
// uses-cert: stamp GOLD 37E8-E2D0-509D-0870
struct SleepStart {
    SleepMinutes minutes;

    /// Same length.
    bool operator==(const SleepStart&) const = default;
};

/// The listener gives the sleep up.
// uses-cert: stamp GOLD DFB8-D9C4-B98E-4527
struct SleepCancel {
    /// There is only one.
    bool operator==(const SleepCancel&) const = default;
};

/// An alarm takes the output over: the sleep steps aside.
// uses-cert: stamp GOLD 9F25-9A13-3C9B-463C
struct SleepYield {
    /// There is only one.
    bool operator==(const SleepYield&) const = default;
};

/// The radio is being switched off: the sleep is over. Unlike a cancel it
/// puts the volume back and leaves standby alone, so nothing unmutes.
// uses-cert: stamp GOLD F4A6-40B1-3A7A-B573
struct SleepStop {
    /// There is only one.
    bool operator==(const SleepStop&) const = default;
};

/// One request to the sleep.
using SleepRequest =
    std::variant<SleepStart, SleepCancel, SleepYield, SleepStop>;

/// Where the sleep is.
enum class SleepPhase : std::uint8_t {
    Idle,
    Running,
    Fading,
    Resuming,
};

/// What the sleep is doing.
// uses-cert: stamp GOLD A455-550E-4402-7ED3
struct SleepStatus {
    SleepPhase phase{SleepPhase::Idle};
    /// Time left, rounded up.
    core::Delay<core::s> remaining{0};
    /// Commands that failed since the start of the radio.
    std::size_t failures{0};
    /// Length chosen for the running sleep; zero with none.
    core::Delay<minute> chosen{0};

    /// Equal when all are equal.
    bool operator==(const SleepStatus&) const = default;
};

/// Why a request was refused.
enum class SleepRequestError : std::uint8_t { AnalogOff };

}  // namespace svc
