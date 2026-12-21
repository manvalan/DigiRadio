// uses-cert: stamp-file GOLD F280-91B2-D237-CED6
/// @file
/// Turns the raw codes of ESP-IDF calls into EspResult values. The forwarders
/// of the seam use these helpers, so that a command returns only its result.
#pragma once

#include <expected>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Result of a command with no value: success, or the code it returned.
// uses-cert: stamp GOLD B092-BB92-3804-0473
[[nodiscard]] inline EspResult<void> statusOf(EspCode code) noexcept
{
    if (code != kEspOk) {
        return std::unexpected(code);
    }
    return {};
}

/// Result of a FreeRTOS call with no value: success when it returned pdPASS,
/// otherwise the code it returned as a failure.
// uses-cert: stamp GOLD 15D5-5536-BEF3-13BE
[[nodiscard]] inline EspResult<void> statusOfFreeRtos(
    std::int32_t freeRtosCode) noexcept
{
    if (freeRtosCode != kFreeRtosPass) {
        return std::unexpected(kEspFail);
    }
    return {};
}

/// Result of a call that also produced a value: the value on success, or the
/// code it returned.
template <typename Payload>
// uses-cert: stamp GOLD D0FC-DFA1-24E8-BD5A
[[nodiscard]] EspResult<Payload> valueOf(EspCode code, Payload payload)
{
    if (code != kEspOk) {
        return std::unexpected(code);
    }
    return payload;
}

}  // namespace boot_shell
