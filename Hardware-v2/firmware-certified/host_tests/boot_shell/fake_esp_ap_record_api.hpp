// uses-cert: stamp-file GOLD D356-CE38-A58A-EA3B
/// @file
/// Fake access point record seam of the boot-shell tests.
#pragma once

#include <algorithm>
#include <optional>
#include <string_view>

#include "boot_shell/esp_ap_record_api.hpp"

namespace boot_shell_test {

/// Answers the record of the network the test associated it with.
// uses-cert: stamp GOLD 4B00-4E31-2358-81BB
class FakeEspApRecordApi final : public boot_shell::IEspApRecordApi {
public:
    /// The name field of the record, none until the test associates.
    std::optional<boot_shell::ApSsidField> field;

    /// Test setup: the station is associated with this network from now on.
    // uses-cert: stamp GOLD 2426-6206-B18D-F7F0
    void associate(std::string_view ssid)
    {
        field.emplace();
        std::ranges::copy(ssid, field->begin());
    }

    /// The scripted field.
    // uses-cert: stamp GOLD 6AA1-F302-2AF4-A759
    [[nodiscard]] std::optional<boot_shell::ApSsidField> ssidField()
        const override
    {
        return field;
    }
};

}  // namespace boot_shell_test
