// uses-cert: stamp-file GOLD 59CB-7B66-7092-2F19
/// @file
/// Fake of the preference port: it keeps the value and counts the writes.
#pragma once

#include "power/i_analog_preference.hpp"

namespace power_test {

/// Preference held in memory, Off until something sets it.
// uses-cert: stamp GOLD D17A-341E-F796-5665
class FakeAnalogPreference final : public power::IAnalogPreference {
public:
    /// The stored value.
    // uses-cert: stamp GOLD 5818-D4F1-0E19-C5A4
    [[nodiscard]] power::AutoPreference current() const override
    {
        return value;
    }

    /// Stores any value and remembers the source that sent it.
    // uses-cert: stamp GOLD 7550-1F71-0938-079A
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
