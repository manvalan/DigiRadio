// uses-cert: stamp-file GOLD 94AA-4A7F-EC7A-50CE
/// @file
/// ESP-IDF implementation of the read-only seam over the OTA data.
#pragma once

#include "boot_shell/esp_ota_state_api.hpp"

namespace boot_shell {

/// Forwards the reads to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD 04B2-4421-BAF6-0657
class IdfOtaStateApi final : public IEspOtaStateApi {
public:
    /// Image state code of the OTA partition of this subtype.
    [[nodiscard]] EspResult<EspCode> slotState(
        std::uint8_t subtype) const override;

    /// Subtype of the boot partition.
    [[nodiscard]] std::optional<std::uint8_t> bootSubtype() const override;
};

}  // namespace boot_shell
