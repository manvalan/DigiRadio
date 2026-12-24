// uses-cert: stamp-file GOLD E76B-CD5C-F694-6CC0
/// @file
/// ESP-IDF forwarder of the access point record seam. Compiled for the
/// target only.
#pragma once

#include <optional>

#include "boot_shell/esp_ap_record_api.hpp"

namespace boot_shell {

/// Reads the record of the access point through ESP-IDF.
// uses-cert: stamp GOLD 9979-3623-87C9-4015
class IdfApRecordApi final : public IEspApRecordApi {
public:
    /// Its network name field, empty when the station has no association.
    [[nodiscard]] std::optional<ApSsidField> ssidField() const override;
};

}  // namespace boot_shell
