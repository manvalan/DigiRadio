// uses-cert: stamp-file GOLD F4F5-0675-F60F-CC0E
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
// uses-cert: stamp GOLD ACDD-097A-6E7B-8493
auto asList(const I2sGpioNumbers& pins) noexcept
{
    return std::array{pins.bclk, pins.ws, pins.dout, pins.din};
}

/// True when two lines share one GPIO.
// uses-cert: stamp GOLD 8BD6-F8E9-8363-E594
bool hasDuplicate(const I2sGpioNumbers& pins) noexcept
{
    auto sorted = asList(pins);
    std::ranges::sort(sorted);
    return std::ranges::adjacent_find(sorted) != sorted.end();
}

/// True when the pin is wired to the analog domain.
// uses-cert: stamp GOLD 761B-FBF3-4478-5BA5
bool isAnalogLine(core::GpioNumber pin) noexcept
{
    return platform::isAnalogDomainPin(pin);
}

/// True when every line is wired to the analog domain.
// uses-cert: stamp GOLD 8A00-4127-7FB1-CAE1
bool allInAnalogDomain(const I2sGpioNumbers& pins) noexcept
{
    return std::ranges::all_of(asList(pins), isAnalogLine);
}

}  // namespace

// uses-cert: stamp GOLD C2EE-10D9-2427-3701
I2sLinkConfig I2sLinkConfig::forBoard() noexcept
{
    const I2sGpioNumbers board{
        platform::kPinI2sBclk,
        platform::kPinI2sWs,
        platform::kPinI2sDout,
        platform::kPinI2sDin};
    return I2sLinkConfig{board, kI2sSampleRate};
}

// uses-cert: stamp GOLD 1844-7E6A-F587-9AD5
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
