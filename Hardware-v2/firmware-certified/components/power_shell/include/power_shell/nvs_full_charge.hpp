// uses-cert: stamp-file GOLD 7732-C56E-D680-9AB6
/// @file
/// The full charge, stored in NVS.
#pragma once

#include <optional>

#include "boot_shell/esp_nvs_api.hpp"
#include "platform/platform_error.hpp"
#include "power/full_charge.hpp"

namespace power_shell {

/// The full charge in the platform namespace, as the raw SOC in four
/// little-endian bytes. A value outside the plausible window is ignored.
// uses-cert: stamp GOLD 059C-DAD5-3183-8171
class NvsFullCharge final : public power::IFullChargeStore {
public:
    /// Uses the NVS seam without opening it yet.
    // uses-cert: stamp GOLD EAE8-63A5-130B-DB2A
    explicit NvsFullCharge(boot_shell::IEspNvsApi& nvs) noexcept
        : nvs_{nvs}
    {
    }

    /// The stored value; nothing when none, unreadable or implausible.
    [[nodiscard]] std::optional<power::FullCharge> load() override;

    /// Stores and commits the value.
    [[nodiscard]] platform::PlatformStatus save(
        power::FullCharge full) override;

private:
    boot_shell::IEspNvsApi& nvs_;
};

}  // namespace power_shell
