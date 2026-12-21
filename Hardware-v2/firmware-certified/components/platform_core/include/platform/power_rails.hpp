// uses-cert: stamp-file GOLD 1B47-16D3-93F2-ECC6
/// @file
/// Switch of the analog power domain of the board.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/explicit_command.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace platform {

class AnalogGate;

/// Owner of the ENABLE_ANALOG line, which powers the Si4684, the ADAU1452
/// and the BT1058. The domain goes on only on a person's command and is
/// switched only through AnalogGate, which floats the analog pins in order
/// and refuses to power on during an OTA.
// uses-cert: stamp GOLD 601C-61E9-1F2E-E812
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
    /// wrap between the two readings.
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
    /// Clock reading when the domain went on; empty while it is off.
    std::optional<std::uint32_t> onSinceMs_;
};

}  // namespace platform
