// uses-cert: stamp-file GOLD ACF7-6364-DA52-E703
/// @file
/// When a critical battery switches the board off.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "power/battery_state.hpp"

namespace power {

/// Whether anything forbids a shutdown in this round.
enum class ShutdownGate : std::uint8_t {
    /// Nothing does.
    Open,
    /// An update is being received, or the image is in its first minutes
    /// of trial.
    Closed,
};

/// What the policy asks for.
enum class ShutdownVerdict : std::uint8_t {
    /// Keep running.
    Wait,
    /// Switch the board off now.
    ShutDown,
};

/// Asks for the shutdown once the battery has been Critical, with the gate
/// open, for kShutdownGrace without a break. Critical is given only for a
/// valid reading of the gauge without input, so an input, an unread gauge,
/// an update or a young image in trial all start the wait again. A clock
/// that went back starts it again too.
// uses-cert: stamp GOLD 42A8-10CE-BD01-3071
class ShutdownPolicy {
public:
    /// Takes the state and the gate of one round.
    void observe(BatteryState state, ShutdownGate gate,
                 core::Instant<core::ms> now) noexcept;

    /// The verdict at the time, after the rounds so far.
    [[nodiscard]] ShutdownVerdict verdict(
        core::Instant<core::ms> now) const noexcept;

private:
    std::optional<core::Instant<core::ms>> since_{};
};

}  // namespace power
