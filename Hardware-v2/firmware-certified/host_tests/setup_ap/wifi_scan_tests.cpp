// uses-cert: stamp-file GOLD 768E-34D9-0235-774E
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
// uses-cert: stamp GOLD A8A9-8823-0108-B98D
api::WifiNetworkView node(std::string ssid, core::Level<core::dBm> rssi)
{
    return api::WifiNetworkView{
        std::move(ssid), rssi, api::WifiSecurity::Wpa2,
        api::WifiChannel::make(kChannel).value()};
}

/// A driver that answers what the test gave it.
// uses-cert: stamp GOLD C5B9-CE9E-6792-94E2
class FakeScanDriver : public setup_ap::IScanDriver {
public:
    /// The next answer of the driver.
    // uses-cert: stamp GOLD 954A-5E21-AD89-F871
    void answer(setup_ap::ScanRecords heard)
    {
        heard_ = std::move(heard);
    }

    /// The time the last scan was given.
    // uses-cert: stamp GOLD EFDB-047D-72AC-82FA
    [[nodiscard]] core::Delay<core::ms> limit() const
    {
        return limit_;
    }

    // uses-cert: stamp GOLD 8FC3-28F2-3F84-2555
    setup_ap::ScanRecords scanAll(core::Delay<core::ms> limit) override
    {
        note(limit);
        return heard_;
    }

private:
    // uses-cert: stamp GOLD 9CAA-21CC-7D80-1B98
    void note(core::Delay<core::ms> limit) { limit_ = limit; }

    setup_ap::ScanRecords heard_{};
    core::Delay<core::ms> limit_{0};
};

/// A driver that fails the test when it is asked to scan.
// uses-cert: stamp GOLD E176-FA5A-2CA4-7DCB
class ForbiddenScanDriver : public setup_ap::IScanDriver {
public:
    // uses-cert: stamp GOLD D451-ADBA-8B2E-65CF
    setup_ap::ScanRecords scanAll(core::Delay<core::ms> /*limit*/) override
    {
        ADD_FAILURE() << "the radio was scanned";
        return {};
    }
};

/// The adapter over the two fakes.
// uses-cert: stamp GOLD E80D-5DF6-BF99-8808
class WifiScanAdapterTest : public ::testing::Test {
protected:
    FakeScanDriver driver_;
    FakeUpdateState update_;
    setup_ap::WifiScanAdapter adapter_{driver_, update_};
};

// uses-cert: stamp GOLD 6D20-3984-3AC6-286E
TEST(RankNetworks, keepsTheStrongestNodeOfEachName)
{
    const auto ranked = setup_ap::rankNetworks(
        {node("casa", kMiddle), node("casa", kStrong)});
    ASSERT_EQ(ranked.size(), 1U);
    EXPECT_EQ(ranked.front().rssi, kStrong);
}

// uses-cert: stamp GOLD 45B6-3963-5429-7213
TEST(RankNetworks, putsTheStrongestFirst)
{
    const auto ranked = setup_ap::rankNetworks(
        {node("a", kWeak), node("b", kStrong), node("c", kMiddle)});
    ASSERT_FALSE(ranked.empty());
    EXPECT_EQ(ranked.front().ssid, "b");
    EXPECT_EQ(ranked.back().ssid, "a");
}

// uses-cert: stamp GOLD CC68-1572-18D7-6FAD
TEST(RankNetworks, leavesOutHiddenNetworks)
{
    const auto ranked = setup_ap::rankNetworks(
        {node("", kStrong), node("casa", kWeak)});
    ASSERT_EQ(ranked.size(), 1U);
    EXPECT_EQ(ranked.front().ssid, "casa");
}

// uses-cert: stamp GOLD F30A-9DBF-FDFE-E930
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

// uses-cert: stamp GOLD B5C2-E79F-27FB-9C69
TEST_F(WifiScanAdapterTest, reportsTheRankedNetworks)
{
    driver_.answer(std::vector{node("a", kWeak), node("b", kStrong)});
    const auto report = adapter_.scan(kDeadline);
    ASSERT_TRUE(report.has_value());
    ASSERT_EQ(report->networks.size(), 2U);
    EXPECT_EQ(report->networks.front().ssid, "b");
}

// uses-cert: stamp GOLD 162F-0250-992D-B935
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

// uses-cert: stamp GOLD BCDF-F08E-EBB9-10A1
TEST_F(WifiScanAdapterTest, isBusyWhenTheRadioIsTaken)
{
    driver_.answer(std::unexpected(setup_ap::ScanError::Busy));
    EXPECT_EQ(adapter_.scan(kDeadline).error(), api::PortFailure::Busy);
}

// uses-cert: stamp GOLD 8B15-5875-9C39-05CB
TEST_F(WifiScanAdapterTest, isUnavailableWhenTheDriverFails)
{
    driver_.answer(std::unexpected(setup_ap::ScanError::Radio));
    EXPECT_EQ(adapter_.scan(kDeadline).error(),
              api::PortFailure::Unavailable);
}

// uses-cert: stamp GOLD F343-C696-9300-7943
TEST_F(WifiScanAdapterTest, isTimedOutWhenTheScanRunsTooLong)
{
    driver_.answer(std::unexpected(setup_ap::ScanError::Timeout));
    EXPECT_EQ(adapter_.scan(kDeadline).error(), api::PortFailure::Timeout);
}

// uses-cert: stamp GOLD 6850-8D0F-D846-C891
TEST_F(WifiScanAdapterTest, neverGivesTheRadioMoreThanItsOwnLimit)
{
    static_cast<void>(adapter_.scan(kDeadline));
    EXPECT_EQ(driver_.limit(), setup_ap::kScanTimeLimit);
}

// uses-cert: stamp GOLD 7D95-64D9-0C17-B9A6
TEST_F(WifiScanAdapterTest, honoursAShorterDeadlineOfTheRoute)
{
    static_cast<void>(adapter_.scan(kShortDeadline));
    EXPECT_EQ(driver_.limit(), kShortDeadline);
}

}  // namespace
}  // namespace setup_ap_test
