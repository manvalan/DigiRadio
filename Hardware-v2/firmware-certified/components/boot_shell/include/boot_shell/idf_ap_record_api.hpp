// uses-cert: stamp-file GOLD 569A-CC7B-9FC1-1782
/// @file
/// ESP-IDF forwarder of the access point record seam. Compiled for the
/// target only.
#pragma once

#include <optional>

#include "boot_shell/esp_ap_record_api.hpp"

namespace boot_shell {

/// Reads the record of the access point through ESP-IDF.
// uses-cert: stamp GOLD 5E6D-194E-8AB7-8353
class IdfApRecordApi final : public IEspApRecordApi {
public:
    /// Its network name field, empty when the station has no association.
    [[nodiscard]] std::optional<ApSsidField> ssidField() const override;
};

}  // namespace boot_shell
