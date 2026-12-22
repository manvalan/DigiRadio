// uses-cert: stamp-file GOLD 40D8-80EA-9421-E67A
/// @file
/// Test double of the battery-fitted preference.
#pragma once

#include <optional>

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/i_battery_fitment.hpp"

namespace power_test {

/// Holds the declaration in memory and records who set it.
// uses-cert: stamp GOLD 289F-8469-82ED-5F37
class FakeBatteryFitment final : public power::IBatteryFitment {
public:
    /// The current declaration.
    // uses-cert: stamp GOLD 9740-7E85-178E-BE81
    [[nodiscard]] power::BatteryFitted fitted() const override
    {
        return value;
    }

    /// Records the call and stores the declaration.
    // uses-cert: stamp GOLD 0200-4CAB-E0F5-6F96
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
