// uses-cert: stamp-file GOLD 2920-588B-340A-9B85
/// @file
/// Factories of the I2S link configuration.
#include "aio/i2s_link_config.hpp"

#include <algorithm>
#include <array>

#include "aio/audio_constants.hpp"
#include "platform/analog_gate.hpp"
#include "platform/board_constants.hpp"

namespace aio {
namespace {

/// The four lines as a list, to check them one by one.
// uses-cert: stamp GOLD D20F-5601-6FFB-5091
auto asList(const I2sGpioNumbers& pins) noexcept
{
    return std::array{pins.bclk, pins.ws, pins.dout, pins.din};
}

/// True when two lines share one GPIO.
// uses-cert: stamp GOLD 5DBC-2285-76C2-D388
bool hasDuplicate(const I2sGpioNumbers& pins) noexcept
{
    auto sorted = asList(pins);
    std::ranges::sort(sorted);
    return std::ranges::adjacent_find(sorted) != sorted.end();
}

/// True when the pin is wired to the analog domain.
// uses-cert: stamp GOLD 8E25-0395-AE1C-CC00
bool isAnalogLine(core::GpioNumber pin) noexcept
{
    return platform::isAnalogDomainPin(pin.value());
}

/// True when every line is wired to the analog domain.
// uses-cert: stamp GOLD EB54-55E9-22DC-BD6B
bool allInAnalogDomain(const I2sGpioNumbers& pins) noexcept
{
    return std::ranges::all_of(asList(pins), isAnalogLine);
}

}  // namespace

// uses-cert: stamp GOLD 8059-CEC4-67BA-4CE1
I2sLinkConfig I2sLinkConfig::forBoard() noexcept
{
    const I2sGpioNumbers board{
        core::GpioNumber::fixed(platform::kPinI2sBclk),
        core::GpioNumber::fixed(platform::kPinI2sWs),
        core::GpioNumber::fixed(platform::kPinI2sDout),
        core::GpioNumber::fixed(platform::kPinI2sDin)};
    return I2sLinkConfig{board, kI2sSampleRate};
}

// uses-cert: stamp GOLD 4D81-C4DE-55C8-012F
std::expected<I2sLinkConfig, I2sConfigError> I2sLinkConfig::make(
    const I2sGpioNumbers& pins, core::Frequency<core::Hz> rate) noexcept
{
    if (hasDuplicate(pins)) {
        return std::unexpected(I2sConfigError::DuplicatePin);
    }
    if (!allInAnalogDomain(pins)) {
        return std::unexpected(I2sConfigError::NotAnalogDomainPin);
    }
    if (rate != kI2sSampleRate) {
        return std::unexpected(I2sConfigError::BadRate);
    }
    return I2sLinkConfig{pins, rate};
}

}  // namespace aio
