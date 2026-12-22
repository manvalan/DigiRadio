// uses-cert: stamp-file GOLD E50F-1D63-3CBC-8A7A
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
// uses-cert: stamp GOLD 5324-ED52-B987-DACE
svc::Station numbered(std::size_t number)
{
    const auto offset =
        kListSpacingKhz * static_cast<std::int32_t>(number);
    return *svc::Station::fm(kLowestFmKhz + offset,
                             *svc::StationName::make(kName));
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
// uses-cert: stamp GOLD 15DC-F059-0020-D833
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
// uses-cert: stamp GOLD C8DF-B0E5-48E8-58B5
Frequencies orderOf(Numbers... numbers)
{
    return {numbered(numbers).fmFrequency()...};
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
// uses-cert: stamp GOLD 8A54-992D-35A0-7B36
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
// uses-cert: stamp GOLD 22B1-0CA7-CCA7-ECCD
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
// uses-cert: stamp GOLD CB15-3C83-8995-E578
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
// uses-cert: stamp GOLD 6E84-4775-7AEB-088D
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
// uses-cert: stamp GOLD 5342-80C1-B62B-6526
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
// uses-cert: stamp GOLD 1F92-338F-3D0A-25A0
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
// uses-cert: stamp GOLD 0E60-8944-1931-56E7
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
// uses-cert: stamp GOLD CD93-F47E-2617-29D9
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
// uses-cert: stamp GOLD 20F2-8332-8D61-8F7C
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
// uses-cert: stamp GOLD 6D34-C288-0EDA-EE55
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
// uses-cert: stamp GOLD CAFB-09A3-1DDC-F641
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
// uses-cert: stamp GOLD 2635-3E0A-6211-3D6E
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
// uses-cert: stamp GOLD 8F8F-6F17-EACD-5705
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
// uses-cert: stamp GOLD 8423-276A-C556-0FC7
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
// uses-cert: stamp GOLD A876-C557-8112-0E60
FakeKeyValueStore damagedFlash()
{
    auto damaged = savedBlob();
    damaged.back() ^= 1;
    FakeKeyValueStore flash;
    flash.state().values[svc::StoreKey::Stations] = damaged;
    return flash;
}

/// The confirmation the listener gives.
// uses-cert: stamp GOLD FA41-CC29-5348-C63E
svc::ResetConfirmation confirmed()
{
    return *svc::ResetConfirmation::make(kConfirmation);
}

}  // namespace

/// The reset writes a valid empty list, and the store works again.
// uses-cert: stamp GOLD 74D8-DE8A-1F2C-7844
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
// uses-cert: stamp GOLD 2062-2CDB-FF26-434C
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
// uses-cert: stamp GOLD BE19-AD2B-2751-F46D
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
// uses-cert: stamp GOLD 03DC-BA84-ABE2-DF4E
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
// uses-cert: stamp GOLD 3551-32C3-DB0A-FA51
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
// uses-cert: stamp GOLD 2AFC-3AD1-D8DB-0E67
TEST(StationStoreTest, ATooLongValueIsUnreadable)
{
    FakeKeyValueStore flash;
    flash.state().readFailure = svc::StoreError::TooLarge;
    StationStore store(flash);
    EXPECT_EQ(store.load().error(), StationLoadError::Corrupt);
    EXPECT_EQ(store.condition(), svc::StationListCondition::Unreadable);
}

/// The reset is reachable through its own port, for the API.
// uses-cert: stamp GOLD F6C1-B73D-503E-3C5D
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
