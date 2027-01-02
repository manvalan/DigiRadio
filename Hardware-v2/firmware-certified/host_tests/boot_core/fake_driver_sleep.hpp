// uses-cert: stamp-file GOLD 2979-919E-37BB-70B3
/// @file
/// A fake driver for the tests of the sleep kept of the Wi-Fi station: it
/// can let the other task ask a new sleep while it is being given one.
#pragma once

#include <cstdint>
#include <deque>
#include <expected>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/kept_power_save.hpp"
#include "boot/roam_types.hpp"

namespace power_save_test {

/// Every sleep the driver took, in the order it took them.
using Taken = std::vector<boot::StationPowerSave>;

/// A driver that records every sleep it takes, refuses while told to, and
/// lets the services task apply each pending sleep while it is being given
/// another, before it takes that one: the steps of §15 intertwined.
// uses-cert: stamp GOLD E2E9-0EFA-68B6-6BA7
struct FakeDriverSleep final : boot::IDriverSleep {
    /// Lets one pending sleep be applied first, then takes the one given.
        // uses-cert: stamp GOLD FE4E-FDE0-FF1E-4394
        std::expected<void, boot::BootError> set(
        boot::StationPowerSave mode) override
    {
        if (keeper != nullptr && !pending.empty()) {
            applyNextPending();
        }
        if (refusing) {
            ++refusals;
            return std::unexpected(boot::BootError::PowerSaveFailed);
        }
        taken.push_back(mode);
        return {};
    }

    /// The services task applies the next pending sleep. Its own set lets
    /// nothing else in: only the start of the station is intertwined.
    // uses-cert: stamp GOLD 44AF-F133-CF09-1B45
    void applyNextPending()
    {
        boot::KeptPowerSave& servicesSide = *keeper;
        const boot::StationPowerSave other = pending.front();
        pending.pop_front();
        keeper = nullptr;
        static_cast<void>(servicesSide.apply(other));
        keeper = &servicesSide;
    }

    /// Every sleep taken, in order: the last is the one the driver holds.
    Taken taken;
    /// Sleeps the services task applies, one inside each later set.
    std::deque<boot::StationPowerSave> pending;
    /// The keeper the services task applies the pending sleeps to.
    boot::KeptPowerSave* keeper = nullptr;
    /// Whether the driver refuses the sleep.
    bool refusing = false;
    /// Sleeps refused so far.
    std::uint32_t refusals = 0;
};

}  // namespace power_save_test
