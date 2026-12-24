// uses-cert: stamp-file GOLD D641-7F1D-DF4D-3933
/// @file
/// Switch of the analog power domain of the board.
#pragma once

#include <atomic>

#include "core/point.hpp"
#include "platform/explicit_command.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace platform {

class AnalogGate;

/// Owner of the ENABLE_ANALOG line, which powers the Si4684, the ADAU1452
/// and the BT1058. The domain goes on only on a person's command and is
/// switched only through AnalogGate, which floats the analog pins in order
/// and refuses to power on during an OTA.
///
/// The gate switches it under its lock, one command at a time; any task may
/// read the state meanwhile.
// uses-cert: stamp GOLD 2339-E6D0-BEF8-E1C5
class PowerRails {
public:
    /// Takes the enable line without touching it; the state is off. Call
    /// AnalogGate::bootSafe() at boot to drive the line low.
    // uses-cert: stamp GOLD 75FD-125D-B043-4DE2
    explicit PowerRails(IGpioPin& enablePin) noexcept : enablePin_{enablePin}
    {
    }

    /// True while the analog domain is powered.
    [[nodiscard]] bool analogEnabled() const noexcept;

    /// True once the domain has been on for kAnalogSettle, at any later
    /// reading of the monotonic clock. A reading taken before power-on is not
    /// settled.
    [[nodiscard]] bool settled(core::Instant<core::ms> now) const noexcept;

private:
    /// The only one that may switch the power.
    friend class AnalogGate;

    /// Powers the analog domain on a person's command and remembers when.
    /// While it is already on, does nothing and keeps the first time. On a
    /// pin error the domain stays off.
    [[nodiscard]] PlatformStatus enableAnalog(
        const ExplicitCommand& command, core::Instant<core::ms> now);

    /// Drives the line low and marks the domain off. On a pin error the
    /// state stays as it was.
    [[nodiscard]] PlatformStatus forceOff();

    IGpioPin& enablePin_;
    /// Whether the line is driven high. Published after onSince_, so a
    /// reader that sees a power-on also sees its time.
    std::atomic<bool> on_{false};
    /// Clock reading of the latest power-on.
    std::atomic<core::Instant<core::ms>> onSince_{
        core::Instant<core::ms>{core::Delay<core::ms>{0}}};
};

}  // namespace platform
