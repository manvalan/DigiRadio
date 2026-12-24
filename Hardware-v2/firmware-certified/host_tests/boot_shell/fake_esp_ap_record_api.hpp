// uses-cert: stamp-file GOLD D162-3383-9EEE-E6D7
/// @file
/// Fake access point record seam of the boot-shell tests.
#pragma once

#include <algorithm>
#include <optional>
#include <string_view>

#include "boot_shell/esp_ap_record_api.hpp"

namespace boot_shell_test {

/// Answers the record of the network the test associated it with.
// uses-cert: stamp GOLD C111-FB0F-A782-0070
class FakeEspApRecordApi final : public boot_shell::IEspApRecordApi {
public:
    /// The name field of the record, none until the test associates.
    std::optional<boot_shell::ApSsidField> field;

    /// Test setup: the station is associated with this network from now on.
    // uses-cert: stamp GOLD 9C0A-3B9C-C7A4-5609
    void associate(std::string_view ssid)
    {
        field.emplace();
        std::ranges::copy(ssid, field->begin());
    }

    /// The scripted field.
    // uses-cert: stamp GOLD 94D1-A46E-7C11-0155
    [[nodiscard]] std::optional<boot_shell::ApSsidField> ssidField()
        const override
    {
        return field;
    }
};

}  // namespace boot_shell_test
