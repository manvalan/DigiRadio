// uses-cert: stamp-file GOLD 6962-2222-BD0D-3E1F
/// @file
/// Turns the raw results of ESP-IDF calls into the results of the board
/// interfaces. No ESP-IDF header is needed, so it is tested on the host.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {

/// The code of an ESP-IDF call, typed where it enters the firmware.
// uses-cert: stamp GOLD D4C5-42A2-7F1F-A457
[[nodiscard]] constexpr EspCode espCodeOf(std::int32_t raw) noexcept
{
    return static_cast<EspCode>(raw);
}

/// Error that stands for a failed ESP-IDF code. A code with no meaning of
/// its own, ESP_FAIL included, is a Driver error. So is
/// ESP_ERR_INVALID_RESPONSE: alone it does not say what went wrong.
[[nodiscard]] platform::PlatformError toPlatformError(EspCode espCode) noexcept;

/// Error of a failed I2C transfer. A transfer that ended with
/// ESP_ERR_INVALID_RESPONSE is told apart by the code of a probe of the
/// same address: not found is Nack, a probe timeout is Timeout, a device
/// that answers is Driver, and any other probe code maps as usual. Every
/// other transfer code maps through toPlatformError and the probe code is
/// ignored.
[[nodiscard]] platform::PlatformError classifyFailedTransfer(
    EspCode transferCode, EspCode probeCode) noexcept;

/// Outcome of a command that returned the ESP-IDF code.
[[nodiscard]] platform::PlatformStatus statusOf(EspCode espCode) noexcept;

/// Bytes sent, from the count a UART write returned: a negative count is a
/// Driver error.
[[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> sentBytes(
    std::int32_t count) noexcept;

/// Bytes received, from the count a UART read returned: no byte is a
/// Timeout and a negative count is a Driver error.
[[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> receivedBytes(
    std::int32_t count) noexcept;

}  // namespace platform_shell
