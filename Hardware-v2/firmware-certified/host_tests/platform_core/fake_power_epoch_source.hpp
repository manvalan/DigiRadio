// uses-cert: stamp-file GOLD 259A-3D8C-A080-D0E3
/// @file
/// An analog supply the test switches.
#pragma once

#include <atomic>

#include "platform/power_epoch_source.hpp"

namespace platform_test {

/// Answers what the test set; on, first power-on, at the start. Safe across
/// tasks.
// uses-cert: stamp GOLD 86AB-E217-ECC6-54CD
class FakePowerEpochSource final : public platform::IPowerEpochSource {
public:
    /// What the test set.
    // uses-cert: stamp GOLD C8D9-05B0-FA11-7A1F
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD 842D-5206-E607-EC10
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch;
    }

    /// Off and on again: a new power-on.
    // uses-cert: stamp GOLD A901-C34F-26C9-0E8A
    void powerCycle() noexcept { epoch = epoch.load().next(); }

    /// The state of the supply.
    std::atomic<bool> on = true;
    /// Current power-on.
    std::atomic<core::PowerEpoch> epoch = core::PowerEpoch::first();
};

}  // namespace platform_test
