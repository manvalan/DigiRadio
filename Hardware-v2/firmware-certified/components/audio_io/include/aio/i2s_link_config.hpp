// uses-cert: stamp-file GOLD C007-92FC-741A-526C
/// @file
/// Validated pins and format of the I2S link.
#pragma once

#include <cstdint>
#include <expected>

#include "core/gpio_number.hpp"
#include "core/quantity.hpp"

namespace aio {

/// GPIO numbers of the four lines of the bus.
// uses-cert: stamp GOLD 3F33-19A3-BCF3-C03F
struct I2sGpioNumbers {
    /// Bit clock.
    core::GpioNumber bclk;
    /// Word select.
    core::GpioNumber ws;
    /// Data toward the codec.
    core::GpioNumber dout;
    /// Data from the codec.
    core::GpioNumber din;

    /// Same numbers on the same lines.
    bool operator==(const I2sGpioNumbers&) const = default;
};

/// Reasons why a configuration is refused.
enum class I2sConfigError : std::uint8_t {
    /// Two lines share one GPIO.
    DuplicatePin,
    /// A line is not among the pins of the analog domain.
    NotAnalogDomainPin,
    /// The sample rate is not the one of the codec.
    BadRate,
};

/// Pins and sample rate of a link that may be opened. Only the factories
/// build one, so every instance is valid.
// uses-cert: stamp GOLD DB8B-9730-F882-95EE
class I2sLinkConfig {
public:
    /// Configuration of the DigiRadio v2 board.
    [[nodiscard]] static I2sLinkConfig forBoard() noexcept;

    /// Validates the pins and the rate chosen by a caller.
    [[nodiscard]] static std::expected<I2sLinkConfig, I2sConfigError>
    make(
        const I2sGpioNumbers& pins,
        core::Frequency<core::Hz> rate) noexcept;

    /// GPIO numbers of the four lines.
    // uses-cert: stamp GOLD E904-A411-4836-A35E
    [[nodiscard]] const I2sGpioNumbers& pins() const noexcept
    {
        return pins_;
    }

    /// Sample rate of the bus.
    // uses-cert: stamp GOLD 675A-2F61-4422-FB72
    [[nodiscard]] core::Frequency<core::Hz> sampleRate() const noexcept
    {
        return rate_;
    }

    /// Same pins and same rate.
    bool operator==(const I2sLinkConfig&) const = default;

private:
    /// Stores values that a factory has already validated.
    // uses-cert: stamp GOLD FB36-D558-2B91-10D4
    I2sLinkConfig(
        const I2sGpioNumbers& pins, core::Frequency<core::Hz> rate) noexcept
        : pins_{pins}, rate_{rate}
    {
    }

    I2sGpioNumbers pins_;
    core::Frequency<core::Hz> rate_;
};

}  // namespace aio
