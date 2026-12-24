// uses-cert: stamp-file GOLD 6799-FDDD-45F7-A747
/// @file
/// The order of the driver calls that open and close the access point.

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "fake_soft_ap.hpp"
#include "setup_ap_shell/soft_access_point.hpp"
#include "soft_ap_test_constants.hpp"

namespace {

using setup_ap::ApError;
using namespace setup_ap_test;
using Calls = std::vector<std::string>;

/// The configuration the tests open with.
// uses-cert: stamp GOLD 6BFE-E44A-4DB3-5244
setup_ap::ApConfig testConfig()
{
    auto passphrase = setup_ap::ApPassphrase::make(kPassphrase);
    return {setup_ap::ApSsid::forBoard(core::MacAddress(kBoardAddress)),
            std::move(passphrase.value())};
}

/// The access point over the recording fakes.
// uses-cert: stamp GOLD D782-3EE4-D563-313D
struct SoftApRig {
    CallLog log;
    FakeStationRadio radio{log};
    FakeSoftApApi api{log};
    setup_ap_shell::SoftAccessPoint accessPoint{radio, api};
};

/// The calls made when this one fails during a start.
// uses-cert: stamp GOLD AE82-5668-D005-36CB
Calls callsWhenFailing(const std::string& call)
{
    SoftApRig rig;
    rig.log.failing = {call};
    const auto started = rig.accessPoint.start(testConfig());
    EXPECT_FALSE(started.has_value());
    EXPECT_EQ(started.error_or(ApError::NoSecret), ApError::Radio);
    return rig.log.calls;
}

constexpr char kConfigure[] = "configure DigiRadio-CC4D";

// uses-cert: stamp GOLD 14B1-0EA4-D4C1-6717
TEST(SoftAccessPointTest, ConfiguresWithTheRadioOffTheAir)
{
    SoftApRig rig;
    ASSERT_TRUE(rig.accessPoint.start(testConfig()).has_value());
    EXPECT_EQ(rig.log.calls, (Calls{"station", "interface", "off", "both",
                                    kConfigure, "on"}));
}

// uses-cert: stamp GOLD A1CB-404B-E952-34DC
TEST(SoftAccessPointTest, StopsAtTheFirstRefusedStep)
{
    EXPECT_EQ(callsWhenFailing("station"), (Calls{"station"}));
    EXPECT_EQ(callsWhenFailing("interface"),
              (Calls{"station", "interface"}));
    EXPECT_EQ(callsWhenFailing("off"),
              (Calls{"station", "interface", "off"}));
}

// uses-cert: stamp GOLD 56C9-F0FB-275C-479E
TEST(SoftAccessPointTest, GoesBackToTheStationWhenTheModeIsRefused)
{
    EXPECT_EQ(callsWhenFailing("both"),
              (Calls{"station", "interface", "off", "both", "leave", "on"}));
}

// uses-cert: stamp GOLD 45E7-01F5-0C79-1F22
TEST(SoftAccessPointTest, NeverStartsAnUnconfiguredAccessPoint)
{
    EXPECT_EQ(callsWhenFailing(kConfigure),
              (Calls{"station", "interface", "off", "both", kConfigure,
                     "leave", "on"}));
}

// uses-cert: stamp GOLD F471-69AC-9AFA-5D10
TEST(SoftAccessPointTest, KeepsTheRadioOffWhenItCannotLeave)
{
    SoftApRig rig;
    rig.log.failing = {kConfigure, "leave"};
    EXPECT_FALSE(rig.accessPoint.start(testConfig()).has_value());
    EXPECT_EQ(rig.log.calls, (Calls{"station", "interface", "off", "both",
                                    kConfigure, "leave"}));
}

// uses-cert: stamp GOLD 12B4-A8B9-8209-8FDA
TEST(SoftAccessPointTest, ClosesByLeavingTheAccessPoint)
{
    SoftApRig rig;
    ASSERT_TRUE(rig.accessPoint.stop().has_value());
    EXPECT_EQ(rig.log.calls, (Calls{"leave"}));
}

// uses-cert: stamp GOLD 9BB6-C447-F639-650A
TEST(SoftAccessPointTest, ReportsARefusedClose)
{
    SoftApRig rig;
    rig.log.failing = {"leave"};
    const auto stopped = rig.accessPoint.stop();
    ASSERT_FALSE(stopped.has_value());
    EXPECT_EQ(stopped.error(), ApError::Radio);
}

}  // namespace
