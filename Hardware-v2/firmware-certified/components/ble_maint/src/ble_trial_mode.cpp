// uses-cert: stamp-file GOLD 467B-2C1F-E789-52B1
/// @file
/// Modes of the trial BLE switch: their names, one for each mode.

#include "ble_maint/ble_trial_mode.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "ble_maint/ble_trial_constants.hpp"

namespace ble_maint {

namespace {

/// Names of the modes, in the order of BleTrialMode.
constexpr auto kModeNames = std::to_array<std::string_view>({
    kBleTrialNormalName,
    kBleTrialOffName,
    kBleTrialOnName,
});

static_assert(kModeNames.size() == std::to_underlying(BleTrialMode::On) + 1,
              "one name for each mode");

}  // namespace

// uses-cert: stamp GOLD C1E4-3E68-6D41-9837
std::expected<BleTrialMode, TrialModeError> parseBleTrialMode(
    std::string_view text) noexcept
{
    for (std::size_t index = 0; index < kModeNames.size(); ++index) {
        if (kModeNames[index] == text) {
            return static_cast<BleTrialMode>(index);
        }
    }
    return std::unexpected(TrialModeError::Unknown);
}

// uses-cert: stamp GOLD FB25-4272-17A5-6806
std::string_view bleTrialModeName(BleTrialMode mode) noexcept
{
    return kModeNames[std::to_underlying(mode)];
}

}  // namespace ble_maint
