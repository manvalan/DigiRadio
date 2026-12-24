// uses-cert: stamp-file GOLD 118E-CCA5-433C-04A8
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
// uses-cert: stamp GOLD 3F81-C91B-A2D1-2370
class NvsFullCharge final : public power::IFullChargeStore {
public:
    /// Uses the NVS seam without opening it yet.
    // uses-cert: stamp GOLD 9B9D-5AA8-9175-016C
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
