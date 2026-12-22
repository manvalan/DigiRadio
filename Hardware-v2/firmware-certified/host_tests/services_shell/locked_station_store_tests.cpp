// uses-cert: stamp-file GOLD D352-D326-7EAC-BDB4
/// @file
/// Tests of the station list shared between tasks; run them with TSan.

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <type_traits>
#include <utility>

#include "../services/fake_key_value_store.hpp"
#include "../services/station_test_constants.hpp"
#include "services_shell_test_constants.hpp"
#include "svc_shell/locked_station_store.hpp"

namespace {

using station_test::FakeKeyValueStore;
using svc::StationListCondition;

// A reference into the list would outlive the lock that guards it.
static_assert(std::is_same_v<
    decltype(std::declval<const svc::IStationStore&>().list()),
    std::vector<svc::Station>>);

/// An FM station at this frequency.
// uses-cert: stamp GOLD 7F6A-3455-AE34-5E71
svc::Station stationAt(core::Frequency<core::kHz> frequency)
{
    return *svc::Station::fm(
        frequency, *svc::StationName::make(station_test::kName));
}

/// Adds and deletes a station again and again, as the HTTP task would.
// uses-cert: stamp GOLD 867C-93F6-D257-E740
void changeRepeatedly(svc::IStationStore& store)
{
    for (std::size_t i = 0; i < services_shell_test::kConcurrentRounds;
         ++i) {
        EXPECT_TRUE(store.add(stationAt(station_test::kHighestFmKhz)));
        EXPECT_TRUE(store.removeAt(*svc::PresetIndex::make(1)));
    }
}

/// Loads and reads, as the services task would.
// uses-cert: stamp GOLD 23C8-03E0-7597-FF13
void loadRepeatedly(svc_shell::LockedStationStore& store)
{
    for (std::size_t i = 0; i < services_shell_test::kConcurrentRounds;
         ++i) {
        EXPECT_TRUE(store.load());
        EXPECT_EQ(store.condition(), StationListCondition::Loaded);
        EXPECT_FALSE(store.list().empty());
    }
}

// uses-cert: stamp GOLD F3CC-0789-8133-7B38
TEST(LockedStationStore, ChangesAndReadsOfTwoTasksDoNotRace)
{
    FakeKeyValueStore flash;
    svc_shell::LockedStationStore store(flash);
    ASSERT_TRUE(store.load());
    ASSERT_TRUE(store.add(stationAt(station_test::kLowestFmKhz)));
    std::thread http([&store] { changeRepeatedly(store); });
    std::thread services([&store] { loadRepeatedly(store); });
    http.join();
    services.join();
    EXPECT_EQ(store.list().size(), 1U);
}

// uses-cert: stamp GOLD C2C9-E7F3-EF95-B568
TEST(LockedStationStore, DelegatesLoadAndChangesToTheStore)
{
    FakeKeyValueStore flash;
    svc_shell::LockedStationStore store(flash);
    EXPECT_EQ(store.condition(), StationListCondition::NotLoaded);
    ASSERT_TRUE(store.load());
    ASSERT_TRUE(store.add(stationAt(station_test::kLowestFmKhz)));
    ASSERT_TRUE(store.add(stationAt(station_test::kHighestFmKhz)));
    ASSERT_TRUE(store.reorder(*svc::PresetIndex::make(1),
                              *svc::PresetIndex::make(0)));
    EXPECT_EQ(store.list().front().fmFrequency(),
              station_test::kHighestFmKhz);
    ASSERT_TRUE(store.removeAt(*svc::PresetIndex::make(0)));
    EXPECT_EQ(store.list().size(), 1U);
    EXPECT_TRUE(flash.state().values.contains(svc::StoreKey::Stations));
}

// uses-cert: stamp GOLD 8B6E-972C-31F6-C7C0
TEST(LockedStationStore, DelegatesTheResetOfAnUnreadableList)
{
    FakeKeyValueStore flash;
    flash.state().readFailure = svc::StoreError::TooLarge;
    svc_shell::LockedStationStore store(flash);
    EXPECT_EQ(store.load().error(), svc::StationLoadError::Corrupt);
    const auto confirmed =
        svc::ResetConfirmation::make(station_test::kConfirmation);
    ASSERT_TRUE(confirmed);
    EXPECT_TRUE(store.resetUnreadable(*confirmed));
    EXPECT_EQ(store.condition(), StationListCondition::Loaded);
}

}  // namespace
