// uses-cert: stamp-file GOLD D96F-D9B6-8417-B042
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
