// uses-cert: stamp-file GOLD EAA8-EF67-9ED9-E21F
/// @file
/// A fake station for the tests of the sleep of the Wi-Fi station.
#pragma once

#include <expected>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/roam_types.hpp"
#include "boot/station_power_save.hpp"

namespace power_save_test {

/// Every sleep asked of the station, in order.
using Asked = std::vector<boot::StationPowerSave>;

/// A station that records every sleep asked and refuses while told to.
// uses-cert: stamp GOLD 1CBE-D782-9EB5-3A4F
struct FakeStation final : boot::IStationPowerSave {
    /// Records the sleep; refuses it while refusing is set.
    // uses-cert: stamp GOLD B4A9-914C-425B-92DB
    std::expected<void, boot::BootError> apply(
        boot::StationPowerSave mode) override
    {
        asked.push_back(mode);
        if (refusing) {
            return std::unexpected(boot::BootError::PowerSaveFailed);
        }
        return {};
    }

    /// Every sleep asked, in order.
    Asked asked;
    /// Whether the radio refuses the sleep.
    bool refusing = false;
};

}  // namespace power_save_test
