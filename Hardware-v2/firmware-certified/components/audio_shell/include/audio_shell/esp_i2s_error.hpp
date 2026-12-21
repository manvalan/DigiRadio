// uses-cert: stamp-file GOLD AA86-84F3-E0C1-CA89
/// @file
/// Turns the code of an ESP-IDF I2S transfer into a link error.
#pragma once

#include "aio/i2s_error.hpp"
#include "audio_shell/esp_i2s_constants.hpp"
#include "audio_shell/esp_i2s_values.hpp"

namespace aio_shell {

/// Link error of a failed transfer. A wait that ran out is told apart,
/// because it may mean that the bus clock is missing.
// uses-cert: stamp GOLD 17D4-E1E7-17ED-E146
[[nodiscard]] constexpr aio::I2sError i2sErrorOf(EspCode code) noexcept
{
    return code == kEspErrTimeout ? aio::I2sError::Timeout
                                  : aio::I2sError::IoFailed;
}

}  // namespace aio_shell
