// uses-cert: stamp-file GOLD ADBA-4DEE-1A76-63BC
/// @file
/// Tests of the legacy JSON turned into a station list.
#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "typed_values.hpp"
#include "legacy_test_constants.hpp"
#include "svc/legacy_station_constants.hpp"
#include "svc/legacy_stations_codec.hpp"
#include "svc/station_constants.hpp"

namespace {

using svc_test::channelOf;

using namespace legacy_test;
using svc::LegacyStationsCodec;

/// A list of one station more than the radio keeps.
// uses-cert: stamp GOLD B1E6-29A2-B475-B8B9
std::string overfullList()
{
    std::string json = kListStart;
    for (std::size_t number = 0; number < kOneTooMany; ++number) {
        const auto khz =
            kLowestKhz + kSpacingKhz * static_cast<std::int32_t>(number);
        json += (number == 0 ? "" : ",") + std::string(kStationStart) +
                std::to_string(khz.value()) + "}";
    }
    return json + kListEnd;
}

/// A list of many objects that hold nothing.
// uses-cert: stamp GOLD C438-522D-3821-B546
std::string listOfEmptyObjects()
{
    std::string json = std::string(kListStart) + "{}";
    for (std::size_t number = 1; number < kManyEmptyObjects; ++number) {
        json += ",{}";
    }
    return json + kListEnd;
}

}  // namespace

/// The list of the plan comes back field by field.
// uses-cert: stamp GOLD 9F55-BC64-BBF3-F4E4
TEST(LegacyStationsCodecTest, ImportsFmAndDabStations)
{
    const auto read = LegacyStationsCodec::decode(kValidList);
    ASSERT_TRUE(read.has_value());
    ASSERT_EQ(read->list.stations().size(), 2);
    EXPECT_EQ(read->skipped, 0);
    const auto& fm = read->list.stations().front();
    EXPECT_EQ(fm.name(), kFirstName);
    EXPECT_EQ(fm.fmFrequency(), kFirstKhz);
    EXPECT_EQ(fm.presetSlot()->number(), kFirstSlot);
    const auto& dab = read->list.stations().back();
    EXPECT_EQ(dab.name(), kSecondName);
    EXPECT_EQ(dab.dabTarget(),
              (svc::DabTarget{channelOf(kSecondIndex), kSecondService,
                              kSecondComponent}));
    EXPECT_FALSE(dab.presetSlot().has_value());
}

/// An empty list is a list, however it is spaced.
// uses-cert: stamp GOLD 546C-5804-AF2E-D983
TEST(LegacyStationsCodecTest, ImportsAnEmptyList)
{
    for (const auto json : kEmptyLists) {
        const auto read = LegacyStationsCodec::decode(json);
        ASSERT_TRUE(read.has_value()) << json;
        EXPECT_TRUE(read->list.stations().empty());
    }
}

/// A broken structure gives nothing at all.
// uses-cert: stamp GOLD B3C5-1B4C-1B9C-36A9
TEST(LegacyStationsCodecTest, RefusesABrokenList)
{
    for (const auto json : kBrokenLists) {
        EXPECT_FALSE(LegacyStationsCodec::decode(json).has_value()) << json;
    }
}

/// A text over the limit is refused even when it is a list.
// uses-cert: stamp GOLD 3681-EF07-840A-A972
TEST(LegacyStationsCodecTest, RefusesATextOverTheLimit)
{
    std::string json = kListStart;
    json.append(svc::kLegacyStationsMaxBytes, ' ');
    json += kListEnd;
    EXPECT_FALSE(LegacyStationsCodec::decode(json).has_value());
}

/// A station the new rules refuse is skipped and counted, the rest stays.
// uses-cert: stamp GOLD A93B-555C-E102-2822
TEST(LegacyStationsCodecTest, SkipsAndCountsRefusedStations)
{
    const auto read = LegacyStationsCodec::decode(kPartlyRefused);
    ASSERT_TRUE(read.has_value());
    ASSERT_EQ(read->list.stations().size(), 1);
    EXPECT_EQ(read->list.stations().front().name(), kFirstName);
    EXPECT_EQ(read->skipped, kPartlyRefusedSkipped);
}

/// Each way a station can be wrong.
// uses-cert: stamp GOLD 2ACA-9724-C3AE-66FF
TEST(LegacyStationsCodecTest, RefusesEachInvalidStation)
{
    for (const auto object : kRefusedStations) {
        const std::string json =
            kListStart + std::string(object) + kListEnd;
        const auto read = LegacyStationsCodec::decode(json);
        ASSERT_TRUE(read.has_value()) << object;
        EXPECT_TRUE(read->list.stations().empty()) << object;
        EXPECT_EQ(read->skipped, 1) << object;
    }
}

/// An unusable component is dropped and the station kept.
// uses-cert: stamp GOLD A929-42E3-7095-9161
TEST(LegacyStationsCodecTest, KeepsAStationWithoutItsUnusableComponent)
{
    const auto read = LegacyStationsCodec::decode(kDroppedComponents);
    ASSERT_TRUE(read.has_value());
    ASSERT_EQ(read->list.stations().size(), 2);
    for (const auto& station : read->list.stations()) {
        EXPECT_FALSE(station.dabTarget()->componentId.has_value());
    }
}

/// A preset key already taken refuses the later station.
// uses-cert: stamp GOLD 8D3E-F518-782C-EFF5
TEST(LegacyStationsCodecTest, SkipsAStationOnATakenKey)
{
    const auto read = LegacyStationsCodec::decode(kSameSlot);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->list.stations().size(), 1);
    EXPECT_EQ(read->skipped, 1);
}

/// The list holds twenty; the next one is skipped.
// uses-cert: stamp GOLD 5EA5-8971-707D-F476
TEST(LegacyStationsCodecTest, SkipsWhatAFullListCannotHold)
{
    const auto read = LegacyStationsCodec::decode(overfullList());
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->list.stations().size(), svc::kMaxStations);
    EXPECT_EQ(read->skipped, 1);
}

/// The counter of skipped stations stops at its largest value.
// uses-cert: stamp GOLD FABB-C82E-1287-9874
TEST(LegacyStationsCodecTest, StopsCountingAtTheCeiling)
{
    const auto read = LegacyStationsCodec::decode(listOfEmptyObjects());
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->skipped, kCounterCeiling);
}
