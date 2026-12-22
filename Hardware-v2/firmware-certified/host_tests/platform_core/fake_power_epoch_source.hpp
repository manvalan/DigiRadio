// uses-cert: stamp-file GOLD F6F8-BE7A-11FC-2A99
/// @file
/// An analog supply the test switches.
#pragma once

#include <atomic>

#include "platform/power_epoch_source.hpp"

namespace platform_test {

/// Answers what the test set; on, first power-on, at the start. Safe across
/// tasks.
// uses-cert: stamp GOLD 19E7-C4A9-721A-2167
class FakePowerEpochSource final : public platform::IPowerEpochSource {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 9AB7-E958-F070-57FD
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD C38F-11E9-5A32-CFFF
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch;
    }

    /// Off and on again: a new power-on.
    // uses-cert: stamp GOLD 2DDD-8A0C-7FBE-0917
    void powerCycle() noexcept { epoch = epoch.load().next(); }

    /// The state of the supply.
    std::atomic<bool> on = true;
    /// Current power-on.
    std::atomic<core::PowerEpoch> epoch = core::PowerEpoch::first();
};

}  // namespace platform_test
