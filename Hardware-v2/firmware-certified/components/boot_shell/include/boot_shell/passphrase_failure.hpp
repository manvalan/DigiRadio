// uses-cert: stamp-file GOLD 8773-A959-C10C-594E
/// @file
/// What a failed NVS read of a stored passphrase means.
#pragma once

#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Reason why a stored passphrase could not be read.
[[nodiscard]] boot::CredError passphraseFailure(EspCode code) noexcept;

}  // namespace boot_shell
