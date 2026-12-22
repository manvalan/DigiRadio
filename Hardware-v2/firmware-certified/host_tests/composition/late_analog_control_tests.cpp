// uses-cert: stamp-file GOLD 2D66-82B7-E54C-799A
/// @file
/// Host tests of the analog control that the start attaches late.

#include <gtest/gtest.h>

#include "composition/late_analog_control.hpp"
#include "fake_analog_preference.hpp"
#include "person_command.hpp"

namespace {

/// Any instant: the fakes do not read the time.
constexpr core::Instant<core::ms> kNow{core::Delay<core::ms>{0}};

/// A control that records the calls it gets and answers Ok.
// uses-cert: stamp GOLD 2DED-BFD7-8260-880B
class RecordingControl final : public power::IAnalogControl {
public:
    // uses-cert: stamp GOLD 7483-CD31-0FF4-6CAE
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& /*command*/,
        core::Instant<core::ms> /*now*/) override
    {
        ++ons;
        return {};
    }

    // uses-cert: stamp GOLD B50C-C0F7-068C-1512
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& /*command*/) override
    {
        ++offs;
        return {};
    }

    // uses-cert: stamp GOLD 9D51-18F6-F186-5E7A
    [[nodiscard]] power::AnalogStatus state(
        core::Instant<core::ms> /*now*/) const override
    {
        return power::AnalogStatus{.state = power::AnalogState::On,
                                   .lastRefusal = power::Refusal::None,
                                   .lastOrigin = power::PowerOrigin::Command,
                                   .autoPreference =
                                       power::AutoPreference::Off};
    }

    /// Calls of turnOn().
    int ons{0};
    /// Calls of turnOff().
    int offs{0};
};

}  // namespace

// uses-cert: stamp GOLD AB5A-2736-FDCD-45E9
TEST(LateAnalogControl, RefusesPowerOnBeforeAttach)
{
    power_test::FakeAnalogPreference preference;
    composition::LateAnalogControl control{preference};
    const auto status = control.turnOn(power_test::command(), kNow);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), platform::PlatformError::NotPowered);
}

// uses-cert: stamp GOLD 4CD7-4F35-D1F9-382D
TEST(LateAnalogControl, PowerOffBeforeAttachIsAlreadyDone)
{
    power_test::FakeAnalogPreference preference;
    composition::LateAnalogControl control{preference};
    EXPECT_TRUE(control.turnOff(power_test::command()).has_value());
}

// uses-cert: stamp GOLD D24F-7B9B-FBEF-C166
TEST(LateAnalogControl, StateBeforeAttachIsOffWithTheStoredPreference)
{
    power_test::FakeAnalogPreference preference;
    preference.value = power::AutoPreference::On;
    const composition::LateAnalogControl control{preference};
    const auto status = control.state(kNow);
    EXPECT_EQ(status.state, power::AnalogState::Off);
    EXPECT_EQ(status.lastRefusal, power::Refusal::None);
    EXPECT_EQ(status.autoPreference, power::AutoPreference::On);
}

// uses-cert: stamp GOLD D37A-45DA-BE28-51D0
TEST(LateAnalogControl, GoesToTheAttachedControl)
{
    power_test::FakeAnalogPreference preference;
    composition::LateAnalogControl control{preference};
    RecordingControl real;
    control.attach(real);
    EXPECT_TRUE(control.turnOn(power_test::command(), kNow).has_value());
    EXPECT_TRUE(control.turnOff(power_test::command()).has_value());
    EXPECT_EQ(control.state(kNow).state, power::AnalogState::On);
    EXPECT_EQ(real.ons, 1);
    EXPECT_EQ(real.offs, 1);
}
