// uses-cert: stamp-file GOLD D079-215D-2460-AA7B
/// @file
/// ESP-IDF implementation of the reset-cause seam.
#pragma once

#include "boot_shell/esp_reset_api.hpp"

namespace boot_shell {

/// Forwards the reset-cause call to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD 42BE-6C18-36BE-7A4C
class IdfResetApi final : public IEspResetApi {
public:
    /// Raw reset code of the last reset, as the chip numbers it.
    [[nodiscard]] EspCode resetCauseCode() const override;
};

}  // namespace boot_shell
