// uses-cert: stamp-file GOLD B871-D12C-97FC-0039
/// @file
/// Fake of the read-only seam over the OTA data: it answers what the test
/// chose for each slot.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "boot/partition_constants.hpp"
#include "boot_shell/esp_ota_state_api.hpp"
#include "boot_shell/ota_subtypes.hpp"

namespace boot_shell_test {

/// Answers the states and the boot partition the test set.
// uses-cert: stamp GOLD 82AE-BC90-755E-8CAF
class FakeEspOtaStateApi final : public boot_shell::IEspOtaStateApi {
public:
    /// State code, or failure code, of each slot.
    std::array<boot_shell::EspResult<boot_shell::EspCode>,
               boot::kOtaSlotCount>
        states{};
    /// Subtype of the boot partition; empty when it cannot be read.
    std::optional<std::uint8_t> boot = boot_shell::subtypeOfSlot(0);

    /// The chosen state of the slot of this subtype.
    // uses-cert: stamp GOLD 30BD-4531-E9EC-49B9
    [[nodiscard]] boot_shell::EspResult<boot_shell::EspCode> slotState(
        std::uint8_t subtype) const override
    {
        return states.at(boot_shell::slotOfSubtype(subtype));
    }

    /// The chosen subtype.
    // uses-cert: stamp GOLD C507-92ED-3FBE-A2EA
    [[nodiscard]] std::optional<std::uint8_t> bootSubtype() const override
    {
        return boot;
    }
};

}  // namespace boot_shell_test
