// uses-cert: stamp-file GOLD CADC-FBF4-475F-8CA7
/// @file
/// Seam over the ESP-IDF calls that read the OTA data of any slot. It has
/// reads only: nothing behind it can change a slot or the OTA data.
#pragma once

#include <cstdint>
#include <optional>

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Read-only access to the OTA data.
// uses-cert: stamp GOLD C704-B47A-EE61-895E
class IEspOtaStateApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspOtaStateApi() = default;

    /// Image state code of the OTA partition of this subtype, or the failure
    /// code; kEspErrNotFound when the OTA data has no record of it.
    [[nodiscard]] virtual EspResult<EspCode> slotState(
        std::uint8_t subtype) const = 0;

    /// Subtype of the boot partition; empty when it cannot be read.
    [[nodiscard]] virtual std::optional<std::uint8_t> bootSubtype() const = 0;
};

}  // namespace boot_shell
