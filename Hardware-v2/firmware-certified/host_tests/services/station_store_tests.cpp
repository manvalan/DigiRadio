// uses-cert: stamp-file GOLD A96B-C652-502F-C147
/// @file
/// Tests of the station list kept in the key-value store.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <vector>

#include "typed_values.hpp"
#include "fake_key_value_store.hpp"
#include "station_test_constants.hpp"
#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_store.hpp"

namespace {

/// The frequency of each station of a list.
using Frequencies = std::vector<std::optional<core::Frequency<core::kHz>>>;

using svc_test::at;

using namespace station_test;
using svc::StationListCondition;
using svc::StationListError;
using svc::StationLoadError;
using svc::StationStore;

/// A different FM station for each number.
// uses-cert: stamp GOLD 5716-B9D8-6760-9B2A
svc::Station numbered(std::size_t number)
{
    const auto offset =
        kListSpacingKhz * static_cast<std::int32_t>(number);
    return *svc::Station::fm(kLowestFmKhz + offset,
                             *svc::StationName::make(kName));
}

/// The stored form of a list with the station 0.
// uses-cert: stamp GOLD BD14-0104-7E99-BE66
std::vector<std::uint8_t> savedBlob()
{
    svc::StationList list;
    EXPECT_TRUE(list.add(numbered(0)).has_value());
    return svc::StationBlobCodec::encode(list);
}

/// The frequencies of the store, in its order.
// uses-cert: stamp GOLD 4629-25DC-B1FD-0D90
Frequencies order(const StationStore& store)
{
    Frequencies khz;
    for (const auto& station : store.list()) {
        khz.push_back(station.fmFrequency());
    }
    return khz;
}

/// The frequencies of the numbered stations, in the order given.
template <typename... Numbers>
// uses-cert: stamp GOLD BC13-9466-2BE3-1793
Frequencies orderOf(Numbers... numbers)
{
    return {numbered(numbers).fmFrequency()...};
}

/// Saves the stations 0, 1, 2 and 3.
// uses-cert: stamp GOLD 3319-B880-2A7C-A336
void fillFew(StationStore& store)
{
    for (std::size_t number = 0; number < kFewStations; ++number) {
        EXPECT_TRUE(store.add(numbered(number)).has_value());
    }
}

}  // namespace

/// A radio with no saved list starts empty and writes nothing.
// uses-cert: stamp GOLD 8101-A3C8-A325-3D1E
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
// uses-cert: stamp GOLD DF65-D7E4-86AD-BD17
TEST(StationStoreTest, LoadsTheSavedList)
{
    FakeKeyValueStore flash;
    flash.state().values[svc::StoreKey::Stations] = savedBlob();
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    ASSERT_EQ(store.list().size(), 1);
    EXPECT_EQ(store.list()[0].fmFrequency(), numbered(0).fmFrequency());
}

/// A damaged or unknown blob is reported and left where it is.
// uses-cert: stamp GOLD 0727-99FD-029E-3660
TEST(StationStoreTest, KeepsABadBlobAndWritesNothing)
{
    auto damaged = savedBlob();
    damaged.back() ^= 1;
    auto unknown = savedBlob();
    unknown[svc::kStationBlobVersionOffset] = kOtherBlobVersion;
    for (const auto& blob : {damaged, unknown}) {
        FakeKeyValueStore flash;
        flash.state().values[svc::StoreKey::Stations] = blob;
        StationStore store(flash);
        EXPECT_EQ(store.load().error(), StationLoadError::Corrupt);
        EXPECT_TRUE(store.list().empty());
        EXPECT_EQ(flash.state().writes, 0);
        EXPECT_EQ(flash.state().values[svc::StoreKey::Stations], blob);
    }
}

/// A failed read is reported and nothing is written.
// uses-cert: stamp GOLD 78D6-0955-9663-01E4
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
// uses-cert: stamp GOLD 8E69-64F3-516B-3A71
TEST(StationStoreTest, SavesOnceOnAdd)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    ASSERT_TRUE(store.add(numbered(0)).has_value());
    EXPECT_EQ(flash.state().writes, 1);
    EXPECT_EQ(flash.state().values[svc::StoreKey::Stations], savedBlob());
    StationStore reloaded(flash);
    ASSERT_TRUE(reloaded.load().has_value());
    EXPECT_EQ(order(reloaded), order(store));
}

/// When the write fails the station is not added.
// uses-cert: stamp GOLD 4507-3ACF-6783-D90C
TEST(StationStoreTest, KeepsTheListWhenAddCannotBeSaved)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    ASSERT_TRUE(store.add(numbered(0)).has_value());
    flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(store.add(numbered(1)).error(),
              StationListError::PersistFailed);
    EXPECT_EQ(order(store), orderOf(0U));
}

/// A change the list refuses is not written, and reading writes nothing.
// uses-cert: stamp GOLD 0BD7-F09A-322F-4796
TEST(StationStoreTest, WritesNothingWhenTheListRefuses)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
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
// uses-cert: stamp GOLD 1331-984A-ACD9-D39C
TEST(StationStoreTest, RemovesAndSavesOrKeepsTheList)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    fillFew(store);
    ASSERT_TRUE(store.removeAt(at(1)).has_value());
    EXPECT_EQ(order(store), orderOf(0U, kThird, kFourth));
    flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(store.removeAt(at(0)).error(), StationListError::PersistFailed);
    EXPECT_EQ(order(store), orderOf(0U, kThird, kFourth));
    const std::size_t writes = flash.state().writes;
    EXPECT_EQ(store.removeAt(at(kFewStations)).error(),
              StationListError::NotFound);
    EXPECT_EQ(flash.state().writes, writes);
}

/// A move is saved; a failed or refused move leaves list and flash.
// uses-cert: stamp GOLD 4B36-D210-AEF4-34C2
TEST(StationStoreTest, ReordersAndSavesOrKeepsTheList)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    fillFew(store);
    ASSERT_TRUE(store.reorder(at(0), at(kThird)).has_value());
    EXPECT_EQ(order(store), orderOf(1U, kThird, 0U, kFourth));
    StationStore reloaded(flash);
    ASSERT_TRUE(reloaded.load().has_value());
    EXPECT_EQ(order(reloaded), order(store));
    flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(store.reorder(at(kThird), at(0)).error(),
              StationListError::PersistFailed);
    EXPECT_EQ(order(store), orderOf(1U, kThird, 0U, kFourth));
    const std::size_t writes = flash.state().writes;
    EXPECT_EQ(store.reorder(at(0), at(kFewStations)).error(),
              StationListError::NotFound);
    EXPECT_EQ(flash.state().writes, writes);
}

/// The store works through the port the network endpoints use.
// uses-cert: stamp GOLD 8A0C-FFAF-2E77-595C
TEST(StationStoreTest, WorksThroughThePort)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    svc::IStationStore& port = store;
    ASSERT_TRUE(port.add(numbered(0)).has_value());
    ASSERT_TRUE(port.add(numbered(1)).has_value());
    ASSERT_TRUE(port.reorder(at(0), at(1)).has_value());
    ASSERT_TRUE(port.removeAt(at(0)).has_value());
    ASSERT_EQ(port.list().size(), 1);
    EXPECT_EQ(port.list()[0].fmFrequency(), numbered(0).fmFrequency());
}

/// A list that could not be read is never written over: after a damaged
/// blob, an unknown version (an older firmware after a rollback) or a read
/// error, every change is refused and the saved bytes stay as they are.
// uses-cert: stamp GOLD F657-DCD9-D340-1515
TEST(StationStoreTest, NeverWritesOverAListItCouldNotRead)
{
    auto damaged = savedBlob();
    damaged.back() ^= 1;
    FakeKeyValueStore flash;
    flash.state().values[svc::StoreKey::Stations] = damaged;
    StationStore store(flash);
    EXPECT_FALSE(store.load().has_value());
    EXPECT_EQ(store.add(numbered(1)).error(),
              StationListError::PersistFailed);
    EXPECT_EQ(flash.state().writes, 0);
    EXPECT_EQ(flash.state().values[svc::StoreKey::Stations], damaged);
}

/// A read error blocks the changes too, until a load succeeds.
// uses-cert: stamp GOLD 2E59-C160-AF37-76C9
TEST(StationStoreTest, ChangesWaitForASuccessfulLoad)
{
    FakeKeyValueStore flash;
    flash.state().readFailure = svc::StoreError::ReadFailed;
    StationStore store(flash);
    EXPECT_EQ(store.add(numbered(0)).error(),
              StationListError::PersistFailed);
    EXPECT_EQ(store.load().error(), StationLoadError::ReadFailed);
    EXPECT_EQ(store.add(numbered(0)).error(),
              StationListError::PersistFailed);
    flash.state().readFailure.reset();
    ASSERT_TRUE(store.load().has_value());
    EXPECT_TRUE(store.add(numbered(0)).has_value());
    EXPECT_EQ(flash.state().writes, 1);
}

/// The store says whether its list is the saved one, so the API can answer
/// "not ready" instead of showing an empty list before the load.
// uses-cert: stamp GOLD E2C3-9DEC-81DF-7136
TEST(StationStoreTest, TellsWhetherTheSavedListIsLoaded)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    EXPECT_NE(store.condition(), StationListCondition::Loaded);
    flash.state().readFailure = svc::StoreError::ReadFailed;
    EXPECT_FALSE(store.load().has_value());
    EXPECT_NE(store.condition(), StationListCondition::Loaded);
    flash.state().readFailure.reset();
    ASSERT_TRUE(store.load().has_value());
    EXPECT_EQ(store.condition(), StationListCondition::Loaded);
}

/// A blob that cannot be understood makes the list unreadable.
// uses-cert: stamp GOLD D944-5A3D-9BD3-9FDB
TEST(StationStoreConditionTest, TellsAnUnreadableList)
{
    auto damaged = savedBlob();
    damaged.back() ^= 1;
    auto unknown = savedBlob();
    unknown[svc::kStationBlobVersionOffset] = kOtherBlobVersion;
    for (const auto& blob : {damaged, unknown}) {
        FakeKeyValueStore flash;
        flash.state().values[svc::StoreKey::Stations] = blob;
        StationStore store(flash);
        const svc::IStationStore& port = store;
        EXPECT_EQ(port.condition(), StationListCondition::NotLoaded);
        EXPECT_FALSE(store.load().has_value());
        EXPECT_EQ(port.condition(), StationListCondition::Unreadable);
        EXPECT_NE(port.condition(), StationListCondition::Loaded);
    }
}

/// A failed read is transient: the list is just not loaded, until a load
/// succeeds.
// uses-cert: stamp GOLD 382B-A6D4-8A81-E892
TEST(StationStoreConditionTest, AFailedReadLeavesTheListNotLoaded)
{
    FakeKeyValueStore flash;
    flash.state().values[svc::StoreKey::Stations] = savedBlob();
    flash.state().readFailure = svc::StoreError::ReadFailed;
    StationStore store(flash);
    EXPECT_FALSE(store.load().has_value());
    EXPECT_EQ(store.condition(), StationListCondition::NotLoaded);
    flash.state().readFailure.reset();
    ASSERT_TRUE(store.load().has_value());
    EXPECT_EQ(store.condition(), StationListCondition::Loaded);
    EXPECT_EQ(store.condition(), StationListCondition::Loaded);
}

/// Only the exact confirmation text gives a confirmation.
// uses-cert: stamp GOLD E930-9F54-FDD8-4567
TEST(ResetConfirmationTest, IsBuiltOnlyFromTheExactText)
{
    static_assert(!std::is_default_constructible_v<svc::ResetConfirmation>);
    EXPECT_TRUE(svc::ResetConfirmation::make(kConfirmation).has_value());
    for (const char* text : {"", kShortConfirmation, kLongConfirmation}) {
        EXPECT_EQ(svc::ResetConfirmation::make(text).error(),
                  StationListError::NotConfirmed);
    }
}

namespace {

/// A flash whose station list cannot be understood.
// uses-cert: stamp GOLD AC63-BDDF-84A8-A3DC
FakeKeyValueStore damagedFlash()
{
    auto damaged = savedBlob();
    damaged.back() ^= 1;
    FakeKeyValueStore flash;
    flash.state().values[svc::StoreKey::Stations] = damaged;
    return flash;
}

/// The confirmation the listener gives.
// uses-cert: stamp GOLD DE04-9786-4C51-99E4
svc::ResetConfirmation confirmed()
{
    return *svc::ResetConfirmation::make(kConfirmation);
}

}  // namespace

/// The reset writes a valid empty list, and the store works again.
// uses-cert: stamp GOLD 2107-AD2D-E770-A251
TEST(StationStoreResetTest, ReplacesAnUnreadableListWithAnEmptyOne)
{
    FakeKeyValueStore flash = damagedFlash();
    StationStore store(flash);
    ASSERT_FALSE(store.load().has_value());
    ASSERT_TRUE(store.resetUnreadable(confirmed()).has_value());
    EXPECT_EQ(store.condition(), StationListCondition::Loaded);
    EXPECT_TRUE(store.list().empty());
    EXPECT_EQ(flash.state().writes, 1);
    EXPECT_EQ(flash.state().values[svc::StoreKey::Stations],
              svc::StationBlobCodec::encode(svc::StationList{}));
    EXPECT_TRUE(store.add(numbered(1)).has_value());
}

/// A list that can be read is never reset, whatever it holds.
// uses-cert: stamp GOLD FB5E-FA65-7519-1B2F
TEST(StationStoreResetTest, NeverTouchesAReadableList)
{
    FakeKeyValueStore saved;
    saved.state().values[svc::StoreKey::Stations] = savedBlob();
    FakeKeyValueStore nothing;
    for (FakeKeyValueStore* flash : {&saved, &nothing}) {
        StationStore store(*flash);
        ASSERT_TRUE(store.load().has_value());
        EXPECT_EQ(store.resetUnreadable(confirmed()).error(),
                  StationListError::NotUnreadable);
        EXPECT_EQ(flash->state().writes, 0);
    }
    EXPECT_EQ(saved.state().values[svc::StoreKey::Stations], savedBlob());
}

/// Neither loading an unreadable list nor a wrong confirmation writes.
// uses-cert: stamp GOLD 958E-201E-78B4-B828
TEST(StationStoreResetTest, IsNeverDoneWithoutAConfirmation)
{
    FakeKeyValueStore flash = damagedFlash();
    const auto before = flash.state().values;
    StationStore store(flash);
    ASSERT_FALSE(store.load().has_value());
    EXPECT_EQ(svc::ResetConfirmation::make(kShortConfirmation).error(),
              StationListError::NotConfirmed);
    EXPECT_EQ(flash.state().writes, 0);
    EXPECT_EQ(flash.state().values, before);
}

/// Before a load, or after a failed read, the reset is refused.
// uses-cert: stamp GOLD 1F23-3C03-A314-1CB1
TEST(StationStoreResetTest, IsRefusedWhileTheListIsNotLoaded)
{
    FakeKeyValueStore flash = damagedFlash();
    StationStore store(flash);
    EXPECT_EQ(store.resetUnreadable(confirmed()).error(),
              StationListError::NotUnreadable);
    flash.state().readFailure = svc::StoreError::ReadFailed;
    ASSERT_FALSE(store.load().has_value());
    EXPECT_EQ(store.condition(), StationListCondition::NotLoaded);
    EXPECT_EQ(store.resetUnreadable(confirmed()).error(),
              StationListError::NotUnreadable);
    EXPECT_EQ(flash.state().writes, 0);
}

/// A reset that cannot be written leaves the old bytes, for this store and
/// for the one of the next start: never a part of a list.
// uses-cert: stamp GOLD 4335-2BBC-A732-526F
TEST(StationStoreResetTest, AFailedWriteLeavesTheListUnreadable)
{
    FakeKeyValueStore flash = damagedFlash();
    const auto before = flash.state().values;
    StationStore store(flash);
    ASSERT_FALSE(store.load().has_value());
    flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(store.resetUnreadable(confirmed()).error(),
              StationListError::PersistFailed);
    EXPECT_EQ(store.condition(), StationListCondition::Unreadable);
    EXPECT_EQ(flash.state().values, before);
    StationStore restarted(flash);
    ASSERT_FALSE(restarted.load().has_value());
    EXPECT_EQ(restarted.condition(), StationListCondition::Unreadable);
    EXPECT_TRUE(restarted.list().empty());
}

/// A saved value too long for the store never becomes readable by retrying,
/// so it is Unreadable (and can be reset), not a transient read failure.
// uses-cert: stamp GOLD F0B0-6C43-D561-BD6C
TEST(StationStoreTest, ATooLongValueIsUnreadable)
{
    FakeKeyValueStore flash;
    flash.state().readFailure = svc::StoreError::TooLarge;
    StationStore store(flash);
    EXPECT_EQ(store.load().error(), StationLoadError::Corrupt);
    EXPECT_EQ(store.condition(), svc::StationListCondition::Unreadable);
}

/// The reset is reachable through its own port, for the API.
// uses-cert: stamp GOLD 628A-CD29-5128-A25A
TEST(StationStoreTest, ResetsThroughItsPort)
{
    auto damaged = savedBlob();
    damaged.back() ^= 1;
    FakeKeyValueStore flash;
    flash.state().values[svc::StoreKey::Stations] = damaged;
    StationStore store(flash);
    EXPECT_FALSE(store.load().has_value());
    svc::IStationReset& reset = store;
    const auto confirmation =
        svc::ResetConfirmation::make(svc::kStationsResetConfirmation);
    ASSERT_TRUE(confirmation.has_value());
    EXPECT_TRUE(reset.resetUnreadable(*confirmation).has_value());
    EXPECT_EQ(store.condition(), StationListCondition::Loaded);
}
