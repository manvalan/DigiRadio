// uses-cert: stamp-file GOLD 847C-488F-A08E-58C1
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
// uses-cert: stamp GOLD 9CB4-5161-64D4-9CB6
struct AnalogSample {
    /// Whether the domain is on.
    AnalogState state;
    /// Which power-on of the domain the reading saw.
    core::PowerEpoch powerEpoch;
};

/// The reading of the view now.
[[nodiscard]] AnalogSample sampleOf(const IAnalogView& view);

/// Counts the continuous time with the analog domain on. Any reading that is
/// off, or that shows a new power-on, starts the count again, and so does
/// restart(): the confirm cycle calls it while the peripherals have not
/// passed. It is written by the confirm task and read by the health route.
// uses-cert: stamp GOLD AB51-86E6-E211-8BD9
class AnalogOnWindow {
public:
    /// Drops the count: the next reading with the domain on starts it.
    void restart();

    /// Takes the reading made at the instant.
    void observe(AnalogSample sample, core::Instant<core::ms> now);

    /// Whole seconds counted without a break up to the instant; zero while
    /// off or after a restart.
    [[nodiscard]] core::Delay<core::s> matured(
        core::Instant<core::ms> now) const;

private:
    mutable std::mutex mutex_;
    std::optional<core::Instant<core::ms>> since_;
    core::PowerEpoch powerEpoch_{core::PowerEpoch::first()};
};

}  // namespace boot
