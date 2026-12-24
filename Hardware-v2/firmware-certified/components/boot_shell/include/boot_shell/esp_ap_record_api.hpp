// uses-cert: stamp-file GOLD 39B1-E21F-20BA-4FD6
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
// uses-cert: stamp GOLD 859D-BA94-4D7B-5963
class IEspApRecordApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspApRecordApi() = default;

    /// Its network name field, empty when the station has no association.
    [[nodiscard]] virtual std::optional<ApSsidField> ssidField() const = 0;
};

}  // namespace boot_shell
