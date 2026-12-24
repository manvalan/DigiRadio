// uses-cert: stamp-file GOLD E393-67B9-0F97-DA41
/// @file
/// Fake of the preference port: it keeps the value and counts the writes.
#pragma once

#include "power/i_analog_preference.hpp"

namespace power_test {

/// Preference held in memory, Off until something sets it.
// uses-cert: stamp GOLD EFDE-FF83-DC9F-ACCC
class FakeAnalogPreference final : public power::IAnalogPreference {
public:
    /// The stored value.
    // uses-cert: stamp GOLD 588C-FD7C-BA2B-746F
    [[nodiscard]] power::AutoPreference current() const override
    {
        return value;
    }

    /// Stores any value and remembers the source that sent it.
    // uses-cert: stamp GOLD 3E76-FEDA-410B-E6A8
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        power::AutoPreference preference) override
    {
        ++writes;
        source = command.source();
        value = preference;
        return {};
    }

    /// The preference the fake holds.
    power::AutoPreference value{power::AutoPreference::Off};
    /// Source of the latest set.
    platform::CommandSource source{};
    /// Calls of set().
    int writes{0};
};

}  // namespace power_test
