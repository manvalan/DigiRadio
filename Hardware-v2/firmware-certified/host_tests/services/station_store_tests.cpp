// uses-cert: stamp-file GOLD 0878-ECA7-4CBB-05CC
/// @file
/// Tests of the station list kept in the key-value store.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "fake_key_value_store.hpp"
#include "station_test_constants.hpp"
#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_store.hpp"

namespace {

using namespace station_test;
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
