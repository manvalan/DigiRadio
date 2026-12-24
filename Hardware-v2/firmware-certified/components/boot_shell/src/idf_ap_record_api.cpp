// uses-cert: stamp-file GOLD D2C0-ADA8-654F-2FF0
/// @file
/// ESP-IDF forwarder of the access point record seam.

#include "boot_shell/idf_ap_record_api.hpp"

#include <algorithm>
#include <iterator>

#include "boot_shell/esp_constants.hpp"
#include "esp_wifi.h"

namespace boot_shell {

// uses-cert: stamp GOLD DCBB-1194-5631-A08F
std::optional<ApSsidField> IdfApRecordApi::ssidField() const
{
    wifi_ap_record_t record{};
    if (esp_wifi_sta_get_ap_info(&record) != kEspOk) {
        return std::nullopt;
    }
    static_assert(std::size(ApSsidField{}) == sizeof(record.ssid));
    ApSsidField field{};
    std::ranges::copy(record.ssid, field.begin());
    return field;
}

}  // namespace boot_shell
