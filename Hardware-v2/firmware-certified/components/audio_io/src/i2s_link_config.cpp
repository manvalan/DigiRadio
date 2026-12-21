// uses-cert: stamp-file GOLD EBA1-A7B1-A519-5CDF
/// @file
/// Factories of the I2S link configuration.
#include "aio/i2s_link_config.hpp"

#include <algorithm>
#include <array>

#include "aio/audio_constants.hpp"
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

}  // namespace

// uses-cert: stamp GOLD 63A0-1472-FEDF-BCAE
I2sLinkConfig I2sLinkConfig::forBoard() noexcept
{
    const I2sGpioNumbers board{
        platform::kPinI2sBclk, platform::kPinI2sWs,
        platform::kPinI2sDout, platform::kPinI2sDin};
    return I2sLinkConfig{board, kI2sSampleRateHz};
}

// uses-cert: stamp GOLD 2F23-6054-C742-7BBA
std::expected<I2sLinkConfig, I2sConfigError> I2sLinkConfig::create(
    const I2sGpioNumbers& pins, std::uint32_t rateHz) noexcept
{
    if (hasDuplicate(pins)) {
        return std::unexpected(I2sConfigError::DuplicatePin);
    }
    return I2sLinkConfig{pins, rateHz};
}

}  // namespace aio
