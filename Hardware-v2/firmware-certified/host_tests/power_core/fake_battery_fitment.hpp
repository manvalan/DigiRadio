// uses-cert: stamp-file GOLD 1851-934A-ECA1-1F08
/// @file
/// Test double of the battery-fitted preference.
#pragma once

#include <optional>

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/i_battery_fitment.hpp"

namespace power_test {

/// Holds the declaration in memory and records who set it.
// uses-cert: stamp GOLD AC9A-5CE3-2DBB-5B00
class FakeBatteryFitment final : public power::IBatteryFitment {
public:
    /// The current declaration.
    // uses-cert: stamp GOLD 6A92-D96A-4F7E-BEF8
    [[nodiscard]] power::BatteryFitted fitted() const override
    {
        return value;
    }

    /// Records the call and stores the declaration.
    // uses-cert: stamp GOLD AD33-DB31-5234-4F25
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        power::BatteryFitted fittedNow) override
    {
        source = command.source();
        value = fittedNow;
        ++writes;
        return {};
    }

    /// What fitted() answers.
    power::BatteryFitted value{power::BatteryFitted::No};
    /// Number of calls of set().
    int writes{0};
    /// Source of the latest command.
    std::optional<platform::CommandSource> source;
};

}  // namespace power_test
