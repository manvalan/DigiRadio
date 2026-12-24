// uses-cert: stamp-file GOLD E06E-4F97-B2B0-F4F6
/// @file
/// Turns the code of an ESP-IDF I2S transfer into a link error.
#pragma once

#include "aio/i2s_error.hpp"
#include "audio_shell/esp_i2s_values.hpp"

namespace aio_shell {

/// Link error of a failed transfer. A wait that ran out is told apart,
/// because it may mean that the bus clock is missing.
// uses-cert: stamp GOLD 1F0D-14E2-2DA4-B257
[[nodiscard]] constexpr aio::I2sError i2sErrorOf(EspCode code) noexcept
{
    return code == EspCode::Timeout ? aio::I2sError::Timeout
                                  : aio::I2sError::IoFailed;
}

}  // namespace aio_shell
