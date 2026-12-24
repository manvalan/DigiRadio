// uses-cert: stamp-file GOLD B810-CC9A-861E-080C
/// @file
/// Seam over the ESP-IDF call that reads the access point of the station.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "boot/wifi_constants.hpp"

namespace boot_shell {

/// The network name as the driver's record holds it: ended by a NUL, which
/// a name of the longest length needs one more byte for.
using ApSsidField = std::array<std::uint8_t, boot::kWifiSsidMaxBytes + 1>;

/// The access point the station is associated with.
// uses-cert: stamp GOLD 5E7B-504E-4A15-081A
class IEspApRecordApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspApRecordApi() = default;

    /// Its network name field, empty when the station has no association.
    [[nodiscard]] virtual std::optional<ApSsidField> ssidField() const = 0;
};

}  // namespace boot_shell
