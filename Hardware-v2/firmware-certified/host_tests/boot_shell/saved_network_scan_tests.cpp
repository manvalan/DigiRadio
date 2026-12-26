// uses-cert: stamp-file GOLD 43C2-7B7E-4AC0-0968
/// @file
/// Host tests of the scan of the saved networks: one scan by name for each,
/// the strongest wins, turns when none is heard, and no scan when not
/// allowed, when the radio is taken or with one network.

#include <string>

#include <gtest/gtest.h>

#include "../boot_core/mirror_fakes.hpp"
#include "../boot_core/test_constants.hpp"
#include "boot/saved_networks.hpp"
#include "boot_shell/saved_network_scan.hpp"
#include "fake_roam_scan_api.hpp"
#include "fake_scan_permit.hpp"

namespace {

using boot_test::kHeardStrong;
using boot_test::kHeardWeak;
constexpr char kOld[] = "home-old-net";
constexpr char kNew[] = "home-new-net";

/// A network of this name.
// uses-cert: stamp GOLD 32D2-9514-4CE7-2182
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid, "a-network-words");
}

/// The two namespaces.
// uses-cert: stamp GOLD AF95-13AA-0108-21E2
struct Namespaces {
    boot_test::SafeFake prod;
    boot_test::SafeFake safe;
};

/// The fake radio and the scanner over it.
// uses-cert: stamp GOLD 2435-C0A1-D03C-5F49
struct Radio {
    boot_shell::ScanTurn turn;
    boot_shell_test::FakeRoamScanApi api{turn};
    boot_shell::RoamScanner scanner{api, turn};
};

/// The scan over the two namespaces and the fake radio.
// uses-cert: stamp GOLD A644-BCA9-CB68-0130
class SavedNetworkScanTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 87F2-E7FA-C2CF-0B39
    SavedNetworkScanTest()
    {
        stores_.prod.state.stored = network(kOld);
        stores_.safe.state.stored = network(kNew);
    }

    /// One survey, then the name it chose, empty for none.
    // uses-cert: stamp GOLD 7C94-65E6-944B-B2AF
    [[nodiscard]] std::string surveyed()
    {
        scan_.survey();
        const auto choice = scan_.choice();
        return choice ? std::string(choice->ssid()) : std::string();
    }

    Namespaces stores_;
    boot::SavedNetworks saved_{stores_.prod, stores_.safe};
    Radio radio_;
    boot_shell_test::FakeScanPermit permit_;
    boot_shell::SavedNetworkScan scan_{{saved_, radio_.scanner, permit_}};
};

}  // namespace

/// Each network is looked for by name; the stronger one is selected.
// uses-cert: stamp GOLD F584-F961-7663-70A5
TEST_F(SavedNetworkScanTest, ChoosesTheStrongestHeard)
{
    radio_.api.air.onAir = {{kOld, kHeardWeak}, {kNew, kHeardStrong}};
    EXPECT_EQ(surveyed(), kNew);
    EXPECT_EQ(radio_.api.air.named, (std::vector<std::string>{kOld, kNew}));
    EXPECT_EQ(saved_.read()->ssid(), kNew);
}

/// A production network that is gone leaves the safe one.
// uses-cert: stamp GOLD F33D-1508-A377-9C61
TEST_F(SavedNetworkScanTest, ChoosesTheOnlyOneHeard)
{
    radio_.api.air.onAir = {{kNew, kHeardWeak}};
    EXPECT_EQ(surveyed(), kNew);
}

/// With none heard the networks take turns.
// uses-cert: stamp GOLD 96E4-1E8E-01B5-960B
TEST_F(SavedNetworkScanTest, NoneHeardTakesTurns)
{
    EXPECT_EQ(surveyed(), kOld);
    EXPECT_EQ(surveyed(), kNew);
    EXPECT_EQ(surveyed(), kOld);
}

/// One saved network leaves nothing to choose: no scan.
// uses-cert: stamp GOLD FA1E-983E-5AD9-FF01
TEST_F(SavedNetworkScanTest, OneNetworkIsNotScanned)
{
    stores_.safe.state.stored.reset();
    EXPECT_EQ(surveyed(), "");
    EXPECT_EQ(radio_.api.state.starts, 0);
}

/// While a scan is not allowed the radio is left alone.
// uses-cert: stamp GOLD E9E8-231D-93B2-7246
TEST_F(SavedNetworkScanTest, NotAllowedDoesNotScan)
{
    permit_.allowed = false;
    radio_.api.air.onAir = {{kNew, kHeardStrong}};
    EXPECT_EQ(surveyed(), "");
    EXPECT_EQ(radio_.api.state.starts, 0);
}

/// An update that starts during the first scan stops the look.
// uses-cert: stamp GOLD 597B-6F53-7BD7-F6E9
TEST_F(SavedNetworkScanTest, ForbiddenMidwayStopsTheLook)
{
    radio_.api.air.onAir = {{kNew, kHeardStrong}};
    radio_.api.state.meanwhile = [this] { permit_.allowed = false; };
    EXPECT_EQ(surveyed(), "");
    EXPECT_EQ(radio_.api.state.starts, 1);
}

/// A radio taken by another scan changes nothing, not even the turn.
// uses-cert: stamp GOLD 0D8F-2830-3BFF-BCA5
TEST_F(SavedNetworkScanTest, ABusyRadioDecidesNothing)
{
    const auto other = radio_.turn.tryTake();
    EXPECT_EQ(surveyed(), "");
    radio_.turn.release();
    EXPECT_TRUE(other);
    EXPECT_EQ(surveyed(), kOld);
}

/// A choice is not kept from one survey to the next.
// uses-cert: stamp GOLD 8376-F2E4-903A-2FA8
TEST_F(SavedNetworkScanTest, ANewSurveyForgetsTheOldChoice)
{
    radio_.api.air.onAir = {{kNew, kHeardStrong}};
    EXPECT_EQ(surveyed(), kNew);
    permit_.allowed = false;
    EXPECT_EQ(surveyed(), "");
}

/// A refused password moves the choice to the other heard network; when
/// that one refuses too, back to the first.
// uses-cert: stamp GOLD A6D7-035B-E1CA-8E21
TEST_F(SavedNetworkScanTest, RefusedPasswordsAlternate)
{
    radio_.api.air.onAir = {{kOld, kHeardStrong}, {kNew, kHeardWeak}};
    ASSERT_EQ(surveyed(), kOld);
    scan_.noteFailure({network(kOld), boot::JoinFailureCause::Authentication});
    EXPECT_EQ(surveyed(), kNew);
    scan_.noteFailure({network(kNew), boot::JoinFailureCause::Authentication});
    EXPECT_EQ(surveyed(), kOld);
}
