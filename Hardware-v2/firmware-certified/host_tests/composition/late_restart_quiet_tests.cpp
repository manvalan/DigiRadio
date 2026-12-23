// uses-cert: stamp-file GOLD D086-C483-0601-4DC1
/// @file
/// Host tests of the mute and analog off before a restart.

#include <gtest/gtest.h>

#include "composition/late_restart_quiet.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"

namespace {

/// Any instant: only the order of the calls matters.
constexpr core::Instant<core::ms> kNow{core::Delay<core::ms>{0}};

/// Mute that counts the calls and can refuse them.
// uses-cert: stamp GOLD CBD1-A7B4-C0E4-624D
class CountingMute final : public svc::IMute {
public:
    // uses-cert: stamp GOLD 919F-32D0-AC82-D6B9
    std::expected<void, svc::SourceError> mute() override
    {
        ++mutes;
        return std::unexpected(svc::SourceError::MuteFailed);
    }

    // uses-cert: stamp GOLD D6A6-B74D-055F-960D
    std::expected<void, svc::SourceError> unmute() override
    {
        ++unmutes;
        return {};
    }

    /// Calls of mute().
    int mutes{0};
    /// Calls of unmute().
    int unmutes{0};
};

}  // namespace

// uses-cert: stamp GOLD E19D-EBCC-D15F-DCC0
TEST(LateRestartQuiet, MutesThroughTheAttachedMute)
{
    platform_test::FakePowerDomain domain;
    composition::LateRestartQuiet quiet{domain.gate};
    CountingMute mute;
    quiet.attach(mute);
    quiet.mute();
    EXPECT_EQ(mute.mutes, 1);
    EXPECT_EQ(mute.unmutes, 0);
}

// uses-cert: stamp GOLD 5382-A998-3B40-61BE
TEST(LateRestartQuiet, ShutsTheAnalogDomainDown)
{
    platform_test::FakePowerDomain domain;
    ASSERT_TRUE(
        domain.gate.enableAnalog(power_test::command(), kNow).has_value());
    composition::LateRestartQuiet quiet{domain.gate};
    quiet.mute();
    EXPECT_TRUE(domain.gate.analogEnabled());
    quiet.analogOff();
    EXPECT_FALSE(domain.gate.analogEnabled());
}
