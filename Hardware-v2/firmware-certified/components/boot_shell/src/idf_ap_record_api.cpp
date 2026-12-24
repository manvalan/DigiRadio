// uses-cert: stamp-file GOLD 60BB-4844-3F22-4841
/// @file
/// ESP-IDF forwarder of the access point record seam.

#include "boot_shell/idf_ap_record_api.hpp"

#include <algorithm>
#include <iterator>

#include "boot_shell/esp_constants.hpp"
#include "esp_wifi.h"

namespace boot_shell {

// uses-cert: stamp GOLD BA39-7F2A-C6F7-951B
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
