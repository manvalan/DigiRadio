// uses-cert: stamp-file GOLD 09DC-99C3-CA0F-E240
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
// uses-cert: stamp GOLD EEBE-4AF4-FC1A-8141
setup_ap::ApConfig testConfig()
{
    auto passphrase = setup_ap::ApPassphrase::make(kPassphrase);
    return {setup_ap::ApSsid::forBoard(core::MacAddress(kBoardAddress)),
            std::move(passphrase.value())};
}

/// The access point over the recording fakes.
// uses-cert: stamp GOLD 2E5D-AB75-80ED-7252
struct SoftApRig {
    CallLog log;
    FakeStationRadio radio{log};
    FakeSoftApApi api{log};
    setup_ap_shell::SoftAccessPoint accessPoint{radio, api};
};

/// The calls made when this one fails during a start.
// uses-cert: stamp GOLD 25E3-8381-9231-978D
Calls callsWhenFailing(const std::string& call)
{
    SoftApRig rig;
    rig.log.failing = call;
    const auto started = rig.accessPoint.start(testConfig());
    EXPECT_FALSE(started.has_value());
    EXPECT_EQ(started.error_or(ApError::NoSecret), ApError::Radio);
    return rig.log.calls;
}

constexpr char kConfigure[] = "configure DigiRadio-CC4D";

// uses-cert: stamp GOLD 38A5-35C2-05EC-3DBB
TEST(SoftAccessPointTest, StartsTheStationBeforeTheAccessPoint)
{
    SoftApRig rig;
    ASSERT_TRUE(rig.accessPoint.start(testConfig()).has_value());
    EXPECT_EQ(rig.log.calls,
              (Calls{"station", "interface", "both", kConfigure}));
}

// uses-cert: stamp GOLD 13E9-4512-E1DF-5EA7
TEST(SoftAccessPointTest, StopsAtTheFirstRefusedStep)
{
    EXPECT_EQ(callsWhenFailing("station"), (Calls{"station"}));
    EXPECT_EQ(callsWhenFailing("interface"),
              (Calls{"station", "interface"}));
    EXPECT_EQ(callsWhenFailing("both"),
              (Calls{"station", "interface", "both"}));
}

// uses-cert: stamp GOLD 073D-C758-C225-032A
TEST(SoftAccessPointTest, ClosesAgainWhenTheConfigurationIsRefused)
{
    EXPECT_EQ(callsWhenFailing(kConfigure),
              (Calls{"station", "interface", "both", kConfigure, "leave"}));
}

// uses-cert: stamp GOLD 746E-04E3-3CD6-6A21
TEST(SoftAccessPointTest, ClosesByLeavingTheAccessPoint)
{
    SoftApRig rig;
    ASSERT_TRUE(rig.accessPoint.stop().has_value());
    EXPECT_EQ(rig.log.calls, (Calls{"leave"}));
}

// uses-cert: stamp GOLD FD5F-BBC8-870D-8629
TEST(SoftAccessPointTest, ReportsARefusedClose)
{
    SoftApRig rig;
    rig.log.failing = "leave";
    const auto stopped = rig.accessPoint.stop();
    ASSERT_FALSE(stopped.has_value());
    EXPECT_EQ(stopped.error(), ApError::Radio);
}

}  // namespace
