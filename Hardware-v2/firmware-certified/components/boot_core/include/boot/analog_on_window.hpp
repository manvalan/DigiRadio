// uses-cert: stamp-file GOLD 8668-2E7E-5E72-3463
/// @file
/// Continuous time the analog domain has been on in the current boot.
#pragma once

#include <cstdint>
#include <mutex>
#include <optional>

#include "boot/analog_view.hpp"
#include "core/point.hpp"
#include "core/power_epoch.hpp"

namespace boot {

/// State of the analog domain at one instant.
enum class AnalogState : std::uint8_t { Off, On };

/// One reading of the analog view.
// uses-cert: stamp GOLD 7D87-1E0C-53F0-9C75
struct AnalogSample {
    /// Whether the domain is on.
    AnalogState state;
    /// Which power-on of the domain the reading saw.
    core::PowerEpoch powerEpoch;
};

/// The reading of the view now.
[[nodiscard]] AnalogSample sampleOf(const IAnalogView& view);

/// Counts the continuous time with the analog domain on. Any reading that is
/// off, or that shows a new power-on, starts the count again. It is written
/// by the confirm task and read by the health route.
// uses-cert: stamp GOLD 3EEA-6D94-D7A0-CA32
class AnalogOnWindow {
public:
    /// Takes the reading made at the instant.
    void observe(AnalogSample sample, core::Instant<core::ms> now);

    /// Whole seconds on without a break up to the instant; zero while off.
    [[nodiscard]] core::Delay<core::s> matured(
        core::Instant<core::ms> now) const;

private:
    mutable std::mutex mutex_;
    std::optional<core::Instant<core::ms>> since_;
    core::PowerEpoch powerEpoch_{core::PowerEpoch::first()};
};

}  // namespace boot
