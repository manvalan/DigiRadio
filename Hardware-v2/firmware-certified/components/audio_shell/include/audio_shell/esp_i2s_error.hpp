// uses-cert: stamp-file GOLD 90EF-F074-4E1E-D9D2
/// @file
/// Turns the code of an ESP-IDF I2S transfer into a link error.
#pragma once

#include "aio/i2s_error.hpp"
#include "audio_shell/esp_i2s_values.hpp"

namespace aio_shell {

/// Link error of a failed transfer. A wait that ran out is told apart,
/// because it may mean that the bus clock is missing.
// uses-cert: stamp GOLD FA98-C82A-25F1-1DBF
[[nodiscard]] constexpr aio::I2sError i2sErrorOf(EspCode code) noexcept
{
    return code == EspCode::Timeout ? aio::I2sError::Timeout
                                  : aio::I2sError::IoFailed;
}

}  // namespace aio_shell
