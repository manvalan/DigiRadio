// uses-cert: stamp-file GOLD 88D9-F0B7-5721-1C47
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
/// intertwines the two tasks of §15 both ways: the services task applies
/// each pending sleep while the driver is being given another, before it
/// takes that one; or the station starts once right after the driver took
/// a sleep, before that set returns.
// uses-cert: stamp GOLD CCD4-6A5C-5F8A-5E23
struct FakeDriverSleep final : boot::IDriverSleep {
    /// Lets one pending sleep be applied first, takes the one given, then
    /// lets the station start once.
    // uses-cert: stamp GOLD 3464-7A81-5469-19B0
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
        if (starter != nullptr) {
            startOnce();
        }
        return {};
    }

    /// The station starts once, inside the set that just took a sleep.
    // uses-cert: stamp GOLD A928-C90B-353A-4387
    void startOnce()
    {
        const boot::KeptPowerSave& station = *starter;
        starter = nullptr;
        static_cast<void>(station.applyKept());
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
    /// The keeper whose station starts once inside the next set.
    const boot::KeptPowerSave* starter = nullptr;
};

}  // namespace power_save_test
