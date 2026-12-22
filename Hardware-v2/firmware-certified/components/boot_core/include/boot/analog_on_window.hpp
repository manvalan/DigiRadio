// uses-cert: stamp-file GOLD 4FD3-C5C8-332A-3573
/// @file
/// Continuous time the analog domain has been on in the current boot.
#pragma once

#include <cstdint>
#include <mutex>
#include <optional>

#include "boot/analog_view.hpp"
#include "core/point.hpp"

namespace boot {

/// State of the analog domain at one instant.
enum class AnalogState : std::uint8_t { Off, On };

/// One reading of the analog view.
// uses-cert: stamp GOLD 7417-9602-62D9-9331
struct AnalogSample {
    /// Whether the domain is on.
    AnalogState state;
    /// Times the domain was powered on since boot.
    std::uint32_t powerCycles;
};

/// The reading of the view now.
[[nodiscard]] AnalogSample sampleOf(const IAnalogView& view);

/// Counts the continuous time with the analog domain on. Any reading that is
/// off, or that shows a new power-on, starts the count again. It is written
/// by the confirm task and read by the health route.
// uses-cert: stamp GOLD 5C49-6BF3-0F97-FBF8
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
    std::uint32_t powerCycles_ = 0;
};

}  // namespace boot
