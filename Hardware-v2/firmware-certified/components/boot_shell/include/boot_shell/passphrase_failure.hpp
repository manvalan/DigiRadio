// uses-cert: stamp-file GOLD 188B-7E3B-0AB1-970B
/// @file
/// What a failed NVS read of a stored passphrase means.
#pragma once

#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Reason why a stored passphrase could not be read.
[[nodiscard]] boot::CredError passphraseFailure(EspCode code) noexcept;

}  // namespace boot_shell
