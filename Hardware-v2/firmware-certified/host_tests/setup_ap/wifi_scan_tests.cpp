// uses-cert: stamp-file GOLD D387-B25C-838A-615A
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
#include "setup_ap/scan_constants.hpp"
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
// uses-cert: stamp GOLD 98CF-95F6-9F85-B6D8
class FakeScanDriver : public setup_ap::IScanDriver {
public:
    /// The next answer of the driver.
    // uses-cert: stamp GOLD 6D85-1012-2E1B-FC44
    void answer(setup_ap::ScanRecords heard)
    {
        heard_ = std::move(heard);
    }

    /// The time the last scan was given.
    // uses-cert: stamp GOLD DBB8-6564-CF71-B2F5
    [[nodiscard]] core::Delay<core::ms> limit() const
    {
        return limit_;
    }

    // uses-cert: stamp GOLD 5596-703B-1D9C-DB52
    setup_ap::ScanRecords scanAll(core::Delay<core::ms> limit) override
    {
        note(limit);
        return heard_;
    }

private:
    // uses-cert: stamp GOLD AF60-5425-9260-E52A
    void note(core::Delay<core::ms> limit) { limit_ = limit; }

    setup_ap::ScanRecords heard_{};
    core::Delay<core::ms> limit_{0};
};

/// A driver that fails the test when it is asked to scan.
// uses-cert: stamp GOLD BB58-8A9A-AADF-EFA8
class ForbiddenScanDriver : public setup_ap::IScanDriver {
public:
    // uses-cert: stamp GOLD 7A64-7143-B215-4FF5
    setup_ap::ScanRecords scanAll(core::Delay<core::ms> /*limit*/) override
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

// uses-cert: stamp GOLD BB1E-AFA3-AF64-2360
TEST_F(WifiScanAdapterTest, isTimedOutWhenTheScanRunsTooLong)
{
    driver_.answer(std::unexpected(setup_ap::ScanError::Timeout));
    EXPECT_EQ(adapter_.scan(kDeadline).error(), api::PortFailure::Timeout);
}

// uses-cert: stamp GOLD 3A94-1AF1-EE9B-FCCE
TEST_F(WifiScanAdapterTest, neverGivesTheRadioMoreThanItsOwnLimit)
{
    static_cast<void>(adapter_.scan(kDeadline));
    EXPECT_EQ(driver_.limit(), setup_ap::kScanTimeLimit);
}

// uses-cert: stamp GOLD 53E3-4462-206B-EB25
TEST_F(WifiScanAdapterTest, honoursAShorterDeadlineOfTheRoute)
{
    static_cast<void>(adapter_.scan(kShortDeadline));
    EXPECT_EQ(driver_.limit(), kShortDeadline);
}

}  // namespace
}  // namespace setup_ap_test
