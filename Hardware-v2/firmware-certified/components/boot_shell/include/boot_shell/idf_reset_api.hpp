// uses-cert: stamp-file GOLD A970-6668-2653-FAC1
/// @file
/// ESP-IDF implementation of the reset-cause seam.
#pragma once

#include "boot_shell/esp_reset_api.hpp"

namespace boot_shell {

/// Forwards the reset-cause call to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD EFBD-58F1-EB54-C2F6
class IdfResetApi final : public IEspResetApi {
public:
    /// Raw reset code of the last reset, as the chip numbers it.
    [[nodiscard]] EspCode resetCauseCode() const override;
};

}  // namespace boot_shell
