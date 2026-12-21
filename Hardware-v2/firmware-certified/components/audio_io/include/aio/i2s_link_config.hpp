// uses-cert: stamp-file GOLD 62C0-ED9F-41EE-74D9
/// @file
/// Validated pins and format of the I2S link.
#pragma once

#include <cstdint>

namespace aio {

/// GPIO numbers of the four lines of the bus.
// uses-cert: stamp GOLD D997-3C47-CE21-7B34
struct I2sGpioNumbers {
    std::uint8_t bclk;
    std::uint8_t ws;
    std::uint8_t dout;
    std::uint8_t din;

    /// Same numbers on the same lines.
    bool operator==(const I2sGpioNumbers&) const = default;
};

/// Pins and sample rate of a link that may be opened. Only the factories
/// build one, so every instance is valid.
// uses-cert: stamp GOLD 00C2-347B-D95F-E778
class I2sLinkConfig {
public:
    /// Configuration of the DigiRadio v2 board.
    [[nodiscard]] static I2sLinkConfig forBoard() noexcept;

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
