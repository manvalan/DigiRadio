// uses-cert: stamp-file GOLD CB76-8A90-907A-3412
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

/// True when the number is a GPIO wired to the analog domain.
// uses-cert: stamp GOLD 19D3-DA35-A377-29FB
bool isAnalogDomainNumber(std::uint8_t number) noexcept
{
    const auto gpio = core::GpioNumber::make(number);
    return gpio && platform::isAnalogDomainPin(*gpio);
}

/// True when every line is wired to the analog domain.
// uses-cert: stamp GOLD 95B1-4C06-692C-B522
bool allInAnalogDomain(const I2sGpioNumbers& pins) noexcept
{
    return std::ranges::all_of(asList(pins), isAnalogDomainNumber);
}

}  // namespace

// uses-cert: stamp GOLD 3D39-C1AE-BE03-CE44
I2sLinkConfig I2sLinkConfig::forBoard() noexcept
{
    const I2sGpioNumbers board{
        platform::kPinI2sBclk.value(), platform::kPinI2sWs.value(),
        platform::kPinI2sDout.value(), platform::kPinI2sDin.value()};
    return I2sLinkConfig{board, kI2sSampleRateHz};
}

// uses-cert: stamp GOLD 40FB-13BC-BF73-18DA
std::expected<I2sLinkConfig, I2sConfigError> I2sLinkConfig::create(
    const I2sGpioNumbers& pins, std::uint32_t rateHz) noexcept
{
    if (hasDuplicate(pins)) {
        return std::unexpected(I2sConfigError::DuplicatePin);
    }
    if (!allInAnalogDomain(pins)) {
        return std::unexpected(I2sConfigError::NotAnalogDomainPin);
    }
    if (rateHz != kI2sSampleRateHz) {
        return std::unexpected(I2sConfigError::BadRate);
    }
    return I2sLinkConfig{pins, rateHz};
}

}  // namespace aio
