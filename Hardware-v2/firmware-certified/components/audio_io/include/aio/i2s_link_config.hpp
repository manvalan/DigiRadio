// uses-cert: stamp-file GOLD 23DA-B0C8-3741-A8A0
/// @file
/// Validated pins and format of the I2S link.
#pragma once

#include <cstdint>
#include <expected>

namespace aio {

/// GPIO numbers of the four lines of the bus.
// uses-cert: stamp GOLD 6066-9FF7-CDC9-440B
struct I2sGpioNumbers {
    /// Bit clock.
    std::uint8_t bclk;
    /// Word select.
    std::uint8_t ws;
    /// Data toward the codec.
    std::uint8_t dout;
    /// Data from the codec.
    std::uint8_t din;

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
// uses-cert: stamp GOLD 4173-EF48-2ACE-F31C
class I2sLinkConfig {
public:
    /// Configuration of the DigiRadio v2 board.
    [[nodiscard]] static I2sLinkConfig forBoard() noexcept;

    /// Validates the pins and the rate chosen by a caller.
    [[nodiscard]] static std::expected<I2sLinkConfig, I2sConfigError>
    create(const I2sGpioNumbers& pins, std::uint32_t rateHz) noexcept;

    /// GPIO numbers of the four lines.
    // uses-cert: stamp GOLD 2626-A684-71BA-E601
    [[nodiscard]] const I2sGpioNumbers& pins() const noexcept
    {
        return pins_;
    }

    /// Sample rate in hertz.
    // uses-cert: stamp GOLD B0C9-B9C7-D9EE-29C9
    [[nodiscard]] std::uint32_t rateHz() const noexcept { return rateHz_; }

    /// Same pins and same rate.
    bool operator==(const I2sLinkConfig&) const = default;

private:
    /// Stores values that a factory has already validated.
    // uses-cert: stamp GOLD A792-F96D-97E3-5FC7
    I2sLinkConfig(const I2sGpioNumbers& pins, std::uint32_t rateHz) noexcept
        : pins_{pins}, rateHz_{rateHz}
    {
    }

    I2sGpioNumbers pins_;
    std::uint32_t rateHz_;
};

}  // namespace aio
