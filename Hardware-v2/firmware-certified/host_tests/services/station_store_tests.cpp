// uses-cert: stamp-file GOLD 77CE-1790-834E-A22F
/// @file
/// Tests of the station list kept in the key-value store.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "fake_key_value_store.hpp"
#include "station_test_constants.hpp"
#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_store.hpp"

namespace {

using namespace station_test;
using svc::StationListError;
using svc::StationLoadError;
using svc::StationStore;

/// A different FM station for each number.
// uses-cert: stamp GOLD 2DA9-229C-4D7C-AF94
svc::Station numbered(std::size_t number)
{
    const auto offset =
        static_cast<std::uint32_t>(number) * kListSpacingKhz;
    return *svc::Station::fm(kLowestFmKhz + offset,
                             *svc::StationName::create(kName));
}

/// The stored form of a list with the station 0.
// uses-cert: stamp GOLD C5D3-25A4-B508-4EFD
std::vector<std::uint8_t> savedBlob()
{
    svc::StationList list;
    EXPECT_TRUE(list.add(numbered(0)).has_value());
    return svc::StationBlobCodec::encode(list);
}

/// The frequencies of the store, in its order.
// uses-cert: stamp GOLD 9447-5843-B97A-98A1
std::vector<std::optional<std::uint32_t>> order(const StationStore& store)
{
    std::vector<std::optional<std::uint32_t>> khz;
    for (const auto& station : store.list()) {
        khz.push_back(station.fmKhz());
    }
    return khz;
}

/// The frequencies of the numbered stations, in the order given.
template <typename... Numbers>
// uses-cert: stamp GOLD 49D8-16A9-265E-D1E7
std::vector<std::optional<std::uint32_t>> orderOf(Numbers... numbers)
{
    return {numbered(numbers).fmKhz()...};
}

/// Saves the stations 0, 1, 2 and 3.
// uses-cert: stamp GOLD AC62-9BE6-B0F2-65AB
void fillFew(StationStore& store)
{
    for (std::size_t number = 0; number < kFewStations; ++number) {
        EXPECT_TRUE(store.add(numbered(number)).has_value());
    }
}

}  // namespace

/// A radio with no saved list starts empty and writes nothing.
// uses-cert: stamp GOLD B8CE-3346-5F04-769D
TEST(StationStoreTest, LoadsAnEmptyListWhenTheKeyHoldsNothing)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    EXPECT_TRUE(store.list().empty());
    EXPECT_EQ(flash.state().reads, 1);
    EXPECT_EQ(flash.state().writes, 0);
}

/// A saved list comes back.
// uses-cert: stamp GOLD 7179-CEB6-E266-B523
TEST(StationStoreTest, LoadsTheSavedList)
{
    FakeKeyValueStore flash;
    flash.state().values[svc::kStationsKey] = savedBlob();
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    ASSERT_EQ(store.list().size(), 1);
    EXPECT_EQ(store.list()[0].fmKhz(), numbered(0).fmKhz());
}

/// A damaged or unknown blob is reported and left where it is.
// uses-cert: stamp GOLD 1BA7-29BF-8B2A-B2A4
TEST(StationStoreTest, KeepsABadBlobAndWritesNothing)
{
    auto damaged = savedBlob();
    damaged.back() ^= 1;
    auto unknown = savedBlob();
    unknown[svc::kStationBlobVersionOffset] = kOtherBlobVersion;
    for (const auto& blob : {damaged, unknown}) {
        FakeKeyValueStore flash;
        flash.state().values[svc::kStationsKey] = blob;
        StationStore store(flash);
        EXPECT_EQ(store.load().error(), StationLoadError::Corrupt);
        EXPECT_TRUE(store.list().empty());
        EXPECT_EQ(flash.state().writes, 0);
        EXPECT_EQ(flash.state().values[svc::kStationsKey], blob);
    }
}

/// A failed read is reported and nothing is written.
// uses-cert: stamp GOLD 0C60-8342-02A7-DC8E
TEST(StationStoreTest, ReportsAFailedRead)
{
    FakeKeyValueStore flash;
    flash.state().readFailure = svc::StoreError::ReadFailed;
    StationStore store(flash);
    EXPECT_EQ(store.load().error(), StationLoadError::ReadFailed);
    EXPECT_TRUE(store.list().empty());
    EXPECT_EQ(flash.state().writes, 0);
}

/// One change, one write, and the written bytes hold the new list.
// uses-cert: stamp GOLD D1ED-59D6-0052-948B
TEST(StationStoreTest, SavesOnceOnAdd)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.add(numbered(0)).has_value());
    EXPECT_EQ(flash.state().writes, 1);
    EXPECT_EQ(flash.state().values[svc::kStationsKey], savedBlob());
    StationStore reloaded(flash);
    ASSERT_TRUE(reloaded.load().has_value());
    EXPECT_EQ(order(reloaded), order(store));
}

/// When the write fails the station is not added.
// uses-cert: stamp GOLD FDB3-D25B-1D9D-1061
TEST(StationStoreTest, KeepsTheListWhenAddCannotBeSaved)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.add(numbered(0)).has_value());
    flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(store.add(numbered(1)).error(),
              StationListError::PersistFailed);
    EXPECT_EQ(order(store), orderOf(0U));
}

/// A change the list refuses is not written, and reading writes nothing.
// uses-cert: stamp GOLD 9796-9D8B-BB21-A12C
TEST(StationStoreTest, WritesNothingWhenTheListRefuses)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    for (std::size_t number = 0; number < kListCapacity; ++number) {
        ASSERT_TRUE(store.add(numbered(number)).has_value());
    }
    const std::size_t writes = flash.state().writes;
    EXPECT_EQ(store.add(numbered(kListCapacity)).error(),
              StationListError::Full);
    EXPECT_EQ(store.list().size(), kListCapacity);
    EXPECT_EQ(flash.state().writes, writes);
}

/// Removal is saved; a failed or refused removal leaves list and flash.
// uses-cert: stamp GOLD 9346-1828-889B-95ED
TEST(StationStoreTest, RemovesAndSavesOrKeepsTheList)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    fillFew(store);
    ASSERT_TRUE(store.removeAt(1).has_value());
    EXPECT_EQ(order(store), orderOf(0U, kThird, kFourth));
    flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(store.removeAt(0).error(), StationListError::PersistFailed);
    EXPECT_EQ(order(store), orderOf(0U, kThird, kFourth));
    const std::size_t writes = flash.state().writes;
    EXPECT_EQ(store.removeAt(kFewStations).error(),
              StationListError::NotFound);
    EXPECT_EQ(flash.state().writes, writes);
}

/// A move is saved; a failed or refused move leaves list and flash.
// uses-cert: stamp GOLD 21C7-DE1F-97F9-C2D5
TEST(StationStoreTest, ReordersAndSavesOrKeepsTheList)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    fillFew(store);
    ASSERT_TRUE(store.reorder(0, kThird).has_value());
    EXPECT_EQ(order(store), orderOf(1U, kThird, 0U, kFourth));
    StationStore reloaded(flash);
    ASSERT_TRUE(reloaded.load().has_value());
    EXPECT_EQ(order(reloaded), order(store));
    flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(store.reorder(kThird, 0).error(),
              StationListError::PersistFailed);
    EXPECT_EQ(order(store), orderOf(1U, kThird, 0U, kFourth));
    const std::size_t writes = flash.state().writes;
    EXPECT_EQ(store.reorder(0, kFewStations).error(),
              StationListError::NotFound);
    EXPECT_EQ(flash.state().writes, writes);
}

/// The store works through the port the network endpoints use.
// uses-cert: stamp GOLD 0BFD-CF94-92B7-911F
TEST(StationStoreTest, WorksThroughThePort)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    svc::IStationStore& port = store;
    ASSERT_TRUE(port.add(numbered(0)).has_value());
    ASSERT_TRUE(port.add(numbered(1)).has_value());
    ASSERT_TRUE(port.reorder(0, 1).has_value());
    ASSERT_TRUE(port.removeAt(0).has_value());
    ASSERT_EQ(port.list().size(), 1);
    EXPECT_EQ(port.list()[0].fmKhz(), numbered(0).fmKhz());
}
