// uses-cert: stamp-file GOLD 131C-7924-3C73-8353
/// @file
/// The sleep last asked of the Wi-Fi station, given to the driver.

#include "boot/kept_power_save.hpp"

#include <cstdint>

#include "boot/power_save_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD A574-03DF-FBE6-0C3F
KeptPowerSave::KeptPowerSave(IDriverSleep& driver) noexcept
    : driver_{driver}
{
}

// uses-cert: stamp GOLD C2D4-AB9C-911C-59B1
std::expected<void, BootError> KeptPowerSave::apply(StationPowerSave mode)
{
    kept_.store(mode);
    return driver_.set(mode);
}

// uses-cert: stamp GOLD A9EA-570A-3E04-5289
std::expected<void, BootError> KeptPowerSave::applyKept() const
{
    for (std::uint32_t round = 0; round < kPowerSaveReapplyLimit; ++round) {
        const StationPowerSave given = kept_.load();
        if (auto taken = driver_.set(given); !taken) {
            return taken;
        }
        // An apply that kept another sleep during the set may have given
        // it before this one: the driver holds the sleep kept only if it
        // did not change.
        if (kept_.load() == given) {
            return {};
        }
    }
    return std::unexpected(BootError::PowerSaveFailed);
}

}  // namespace boot
