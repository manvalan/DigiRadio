// uses-cert: stamp-file GOLD 8814-468A-7088-2DCC
/// @file
/// The networks offered by the setup page.

#include <expected>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "fake_update_state.hpp"
#include "scan_test_constants.hpp"
#include "setup_ap/rank_networks.hpp"
#include "setup_ap/wifi_scan_adapter.hpp"

namespace setup_ap_test {
namespace {

/// A record of a node with this name and signal.
// uses-cert: stamp GOLD 23F3-E245-3915-60E7
api::WifiNetworkView node(std::string ssid, core::Level<core::dBm> rssi)
{
    return api::WifiNetworkView{
        std::move(ssid), rssi, api::WifiSecurity::Wpa2,
        api::WifiChannel::make(kChannel).value()};
}

/// A driver that answers what the test gave it.
// uses-cert: stamp GOLD C5A8-9AC2-B06F-2A11
class FakeScanDriver : public setup_ap::IScanDriver {
public:
    /// The next answer of the driver.
    // uses-cert: stamp GOLD 6D85-1012-2E1B-FC44
    void answer(setup_ap::ScanRecords heard)
    {
        heard_ = std::move(heard);
    }

    // uses-cert: stamp GOLD A3B7-9DB3-6B14-AE76
    setup_ap::ScanRecords scanAll() override
    {
        return heard_;
    }

private:
    setup_ap::ScanRecords heard_{};
};

/// A driver that fails the test when it is asked to scan.
// uses-cert: stamp GOLD CFD3-2A86-7EAA-781E
class ForbiddenScanDriver : public setup_ap::IScanDriver {
public:
    // uses-cert: stamp GOLD 0A92-1E20-7CFD-F8FF
    setup_ap::ScanRecords scanAll() override
    {
        ADD_FAILURE() << "the radio was scanned";
        return {};
    }
};

/// The adapter over the two fakes.
// uses-cert: stamp GOLD 1C98-E92D-DDED-F21A
class WifiScanAdapterTest : public ::testing::Test {
protected:
    FakeScanDriver driver_;
    FakeUpdateState update_;
    setup_ap::WifiScanAdapter adapter_{driver_, update_};
};

// uses-cert: stamp GOLD 4700-227A-E654-C1B3
TEST(RankNetworks, keepsTheStrongestNodeOfEachName)
{
    const auto ranked = setup_ap::rankNetworks(
        {node("casa", kMiddle), node("casa", kStrong)});
    ASSERT_EQ(ranked.size(), 1U);
    EXPECT_EQ(ranked.front().rssi, kStrong);
}

// uses-cert: stamp GOLD E1B7-FB86-C856-0894
TEST(RankNetworks, putsTheStrongestFirst)
{
    const auto ranked = setup_ap::rankNetworks(
        {node("a", kWeak), node("b", kStrong), node("c", kMiddle)});
    ASSERT_FALSE(ranked.empty());
    EXPECT_EQ(ranked.front().ssid, "b");
    EXPECT_EQ(ranked.back().ssid, "a");
}

// uses-cert: stamp GOLD 304A-1656-E560-C308
TEST(RankNetworks, leavesOutHiddenNetworks)
{
    const auto ranked = setup_ap::rankNetworks(
        {node("", kStrong), node("casa", kWeak)});
    ASSERT_EQ(ranked.size(), 1U);
    EXPECT_EQ(ranked.front().ssid, "casa");
}

// uses-cert: stamp GOLD FCF1-DD34-BFA8-E8C5
TEST(RankNetworks, keepsOnlyTheStrongestOfACrowd)
{
    std::vector<api::WifiNetworkView> heard;
    for (std::size_t index = 0; index < kCrowd; ++index) {
        heard.push_back(node(std::to_string(index), kWeak));
    }
    heard.push_back(node("vicina", kStrong));
    const auto ranked = setup_ap::rankNetworks(std::move(heard));
    ASSERT_EQ(ranked.size(), kListed);
    EXPECT_EQ(ranked.front().ssid, "vicina");
}

// uses-cert: stamp GOLD 8D08-32EA-00E1-3C1B
TEST_F(WifiScanAdapterTest, reportsTheRankedNetworks)
{
    driver_.answer(std::vector{node("a", kWeak), node("b", kStrong)});
    const auto report = adapter_.scan(kDeadline);
    ASSERT_TRUE(report.has_value());
    ASSERT_EQ(report->networks.size(), 2U);
    EXPECT_EQ(report->networks.front().ssid, "b");
}

// uses-cert: stamp GOLD 4998-CD11-5DF8-7B92
TEST(WifiScanDuringUpdate, isBusyAndLeavesTheRadioAlone)
{
    ForbiddenScanDriver driver;
    FakeUpdateState update;
    update.begin();
    setup_ap::WifiScanAdapter adapter{driver, update};
    const auto report = adapter.scan(kDeadline);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), api::PortFailure::Busy);
}

// uses-cert: stamp GOLD D99D-A7DC-05AF-A509
TEST_F(WifiScanAdapterTest, isBusyWhenTheRadioIsTaken)
{
    driver_.answer(std::unexpected(setup_ap::ScanError::Busy));
    EXPECT_EQ(adapter_.scan(kDeadline).error(), api::PortFailure::Busy);
}

// uses-cert: stamp GOLD 5868-4CBC-905F-E4ED
TEST_F(WifiScanAdapterTest, isUnavailableWhenTheDriverFails)
{
    driver_.answer(std::unexpected(setup_ap::ScanError::Radio));
    EXPECT_EQ(adapter_.scan(kDeadline).error(),
              api::PortFailure::Unavailable);
}

}  // namespace
}  // namespace setup_ap_test
