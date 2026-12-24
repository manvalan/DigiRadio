// uses-cert: stamp-file GOLD B5CF-6699-8F0E-47DE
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
// uses-cert: stamp GOLD 71A8-98C6-945E-4187
class CountingMute final : public svc::IMute {
public:
    // uses-cert: stamp GOLD 0A0B-94FA-92FD-B018
    std::expected<void, svc::SourceError> mute() override
    {
        ++mutes;
        return std::unexpected(svc::SourceError::MuteFailed);
    }

    // uses-cert: stamp GOLD 2BC8-88E2-CEC3-452E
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

// uses-cert: stamp GOLD 3D4C-1E1F-5AD0-A9F2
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

// uses-cert: stamp GOLD C463-B60E-9CA4-AB54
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
