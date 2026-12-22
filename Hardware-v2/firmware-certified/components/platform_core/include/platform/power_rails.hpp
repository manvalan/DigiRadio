// uses-cert: stamp-file GOLD 4957-49F6-33CC-13EF
/// @file
/// Switch of the analog power domain of the board.
#pragma once

#include <atomic>
#include <cstdint>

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
// uses-cert: stamp GOLD 6341-CBE0-C069-155A
class PowerRails {
public:
    /// Takes the enable line without touching it; the state is off. Call
    /// AnalogGate::bootSafe() at boot to drive the line low.
    // uses-cert: stamp GOLD D2AF-EC16-EE12-4D14
    explicit PowerRails(IGpioPin& enablePin) noexcept : enablePin_{enablePin}
    {
    }

    /// True while the analog domain is powered.
    [[nodiscard]] bool analogEnabled() const noexcept;

    /// True once the domain has been on for kAnalogSettleMs. The clock may
    /// wrap between the two readings. A reading taken before power-on is not
    /// settled. Once a query has seen the domain settled, it stays so until
    /// the power goes off, however far the clock goes; the query remembers
    /// this in an idempotent cache that no caller can tell apart.
    [[nodiscard]] bool settled(std::uint32_t nowMs) const noexcept;

private:
    /// The only one that may switch the power.
    friend class AnalogGate;

    /// Powers the analog domain on a person's command and remembers when.
    /// While it is already on, does nothing and keeps the first time. On a
    /// pin error the domain stays off.
    [[nodiscard]] PlatformStatus enableAnalog(
        const ExplicitCommand& command, std::uint32_t nowMs);

    /// Drives the line low and marks the domain off. On a pin error the
    /// state stays as it was.
    [[nodiscard]] PlatformStatus forceOff();

    /// Cuts the power of the analog domain. On a pin error the state
    /// stays as it was.
    [[nodiscard]] PlatformStatus disableAnalog();

    IGpioPin& enablePin_;
    /// Counts the switches: odd while the domain is on. Published after
    /// onSinceMs_, so a reader that sees a power-on also sees its time.
    std::atomic<std::uint32_t> epoch_{0};
    /// Clock reading of the latest power-on.
    std::atomic<std::uint32_t> onSinceMs_{0};
    /// The latest epoch a query saw settled. It names the power-on, so a
    /// late writer cannot mark a newer one as settled.
    mutable std::atomic<std::uint32_t> settledEpoch_{0};
};

}  // namespace platform
