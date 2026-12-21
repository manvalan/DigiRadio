// uses-cert: stamp-file GOLD 3EDD-C916-1F59-DDD0
/// @file
/// Factories of the I2S link configuration.
#include "aio/i2s_link_config.hpp"

#include "aio/audio_constants.hpp"
#include "platform/board_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD E3C0-1562-BD10-42E4
I2sLinkConfig I2sLinkConfig::forBoard() noexcept
{
    const I2sGpioNumbers board{
        platform::kPinI2sBclk, platform::kPinI2sWs,
        platform::kPinI2sDout, platform::kPinI2sDin};
    return I2sLinkConfig{board, kI2sSampleRateHz};
}

}  // namespace aio
