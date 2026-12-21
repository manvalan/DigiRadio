// uses-cert: stamp-file GOLD 5983-FE87-38B8-02E7
/// @file
/// Tests of the stored form of the station list.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "typed_values.hpp"
#include "ble_maint/crc32.hpp"
#include "station_test_constants.hpp"
#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_list.hpp"

namespace {

using svc_test::channelOf;

using namespace station_test;
using svc::StationBlobCodec;
using svc::StationBlobError;
using svc::StationList;

/// An FM station with a preset key.
// uses-cert: stamp GOLD 8ACB-5416-F689-E8BB
svc::Station fmStation()
{
    return *svc::Station::fm(kHighestFmKhz, *svc::StationName::make(kName),
                             *svc::PresetSlot::make(kHighestSlot));
}

/// The stored form of a list with that FM station.
// uses-cert: stamp GOLD 6A1D-5FFC-DD21-8E1F
std::vector<std::uint8_t> encodedFm()
{
    StationList list;
    EXPECT_TRUE(list.add(fmStation()).has_value());
    return StationBlobCodec::encode(list);
}

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD 8EAD-39CC-A44B-0D2C
std::vector<std::uint8_t> resealed(std::vector<std::uint8_t> bytes)
{
    const std::size_t body = bytes.size() - svc::kStationBlobWordBytes;
    const std::uint32_t crc = ble_maint::crc32({bytes.data(), body});
    for (std::size_t index = 0; index < svc::kStationBlobWordBytes; ++index) {
        bytes[body + index] = static_cast<std::uint8_t>(
            crc >> (index * svc::kStationBlobByteBits));
    }
    return bytes;
}

/// Checks that two stations have the same band, target, name and key.
// uses-cert: stamp GOLD 3DF1-1BC8-0620-9F65
void expectSame(const svc::Station& left, const svc::Station& right)
{
    EXPECT_EQ(left.band(), right.band());
    EXPECT_TRUE(left.sameTuneTarget(right));
    EXPECT_EQ(left.name(), right.name());
    EXPECT_EQ(left.presetSlot(), right.presetSlot());
}

/// Encodes the list, decodes the bytes and compares station by station.
// uses-cert: stamp GOLD FDAC-98FC-D9AA-A934
void expectRoundTrip(const StationList& list)
{
    const auto decoded =
        StationBlobCodec::decode(StationBlobCodec::encode(list));
    ASSERT_TRUE(decoded.has_value());
    ASSERT_EQ(decoded->stations().size(), list.stations().size());
    for (std::size_t index = 0; index < list.stations().size(); ++index) {
        expectSame(decoded->stations()[index], list.stations()[index]);
    }
}

/// A DAB station with that target and no preset key.
// uses-cert: stamp GOLD AD49-0886-6C9B-90BB
svc::Station dabStation(svc::DabTarget target)
{
    return *svc::Station::dab(target, *svc::StationName::make(kName));
}

/// The FM blob with one byte of its record replaced, resealed.
// uses-cert: stamp GOLD DC9B-EA28-ECE8-783F
std::vector<std::uint8_t> patched(std::size_t offset, std::uint8_t value)
{
    auto bytes = encodedFm();
    bytes[svc::kStationBlobHeaderBytes + offset] = value;
    return resealed(bytes);
}

/// The bytes are refused as corrupt.
// uses-cert: stamp GOLD 5CD4-45AF-D098-BB3E
void expectCorrupt(const std::vector<std::uint8_t>& bytes)
{
    const auto decoded = StationBlobCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), StationBlobError::Corrupt);
}

/// A different FM station for each number, with the longest name.
// uses-cert: stamp GOLD C6DB-5460-0D3F-F6D7
svc::Station longNamed(std::size_t number)
{
    const auto offset =
        kListSpacingKhz * static_cast<std::int32_t>(number);
    return *svc::Station::fm(kLowestFmKhz + offset,
                             *svc::StationName::make(kLongestName));
}

}  // namespace

/// An empty list is a version, a count of zero and the CRC-32.
// uses-cert: stamp GOLD 612E-50D8-0705-AD59
TEST(StationBlobCodecTest, EncodesAnEmptyListAsHeaderAndChecksum)
{
    const auto bytes = StationBlobCodec::encode(StationList{});
    ASSERT_EQ(bytes.size(), kEmptyBlobBytes);
    EXPECT_EQ(bytes[svc::kStationBlobVersionOffset], svc::kStationBlobVersion);
    EXPECT_EQ(bytes[svc::kStationBlobCountOffset], 0);
}

/// An FM record has its fields at fixed places.
// uses-cert: stamp GOLD 5A57-8C41-587C-65AC
TEST(StationBlobCodecTest, EncodesAnFmStationAsAFixedRecord)
{
    StationList list;
    ASSERT_TRUE(list.add(fmStation()).has_value());
    const auto bytes = StationBlobCodec::encode(list);
    ASSERT_EQ(bytes.size(), kEmptyBlobBytes + svc::kStationRecordBytes);
    const std::size_t record = svc::kStationBlobHeaderBytes;
    EXPECT_EQ(bytes[record + svc::kStationHasSlotOffset], 1);
    EXPECT_EQ(bytes[record + svc::kStationSlotOffset], kHighestSlot);
    EXPECT_EQ(bytes[record + svc::kStationNameLengthOffset],
              std::string_view(kName).size());
    EXPECT_EQ(bytes[record + svc::kStationNameOffset], kName[0]);
}

/// An empty list comes back empty.
// uses-cert: stamp GOLD 80AA-379F-42B2-4661
TEST(StationBlobCodecTest, DecodesAnEmptyList)
{
    const auto decoded =
        StationBlobCodec::decode(StationBlobCodec::encode(StationList{}));
    ASSERT_TRUE(decoded.has_value());
    EXPECT_TRUE(decoded->stations().empty());
}

/// Another version is named as such, whatever follows it.
// uses-cert: stamp GOLD FC39-9DD8-E353-7C8A
TEST(StationBlobCodecTest, RefusesAnotherVersionBeforeAnythingElse)
{
    const std::vector<std::uint8_t> bytes{kOtherBlobVersion};
    EXPECT_EQ(StationBlobCodec::decode(bytes).error(),
              StationBlobError::UnknownVersion);
    EXPECT_EQ(StationBlobCodec::decode({}).error(), StationBlobError::Corrupt);
}

/// A changed byte no longer matches the CRC-32.
// uses-cert: stamp GOLD 0A13-F278-1D5C-E678
TEST(StationBlobCodecTest, RefusesAWrongChecksum)
{
    auto bytes = StationBlobCodec::encode(StationList{});
    bytes.back() ^= 1;
    EXPECT_EQ(StationBlobCodec::decode(bytes).error(),
              StationBlobError::Corrupt);
}

/// A cut or lengthened blob is refused even with a matching CRC-32.
// uses-cert: stamp GOLD 1779-BC7F-0026-EDF7
TEST(StationBlobCodecTest, RefusesALengthThatDoesNotMatchTheCount)
{
    const auto whole = encodedFm();
    auto cut = whole;
    cut.pop_back();
    EXPECT_EQ(StationBlobCodec::decode(cut).error(),
              StationBlobError::Corrupt);
    auto longer = whole;
    longer.push_back(0);
    EXPECT_EQ(StationBlobCodec::decode(resealed(longer)).error(),
              StationBlobError::Corrupt);
    const std::vector<std::uint8_t> header{svc::kStationBlobVersion};
    EXPECT_EQ(StationBlobCodec::decode(header).error(),
              StationBlobError::Corrupt);
}

/// More records than the list holds are refused, even when well formed.
// uses-cert: stamp GOLD 1923-A401-1945-6A56
TEST(StationBlobCodecTest, RefusesACountAboveCapacity)
{
    std::vector<std::uint8_t> bytes{svc::kStationBlobVersion, kCountAboveList};
    bytes.resize(kEmptyBlobBytes + kCountAboveList * svc::kStationRecordBytes);
    EXPECT_EQ(StationBlobCodec::decode(resealed(bytes)).error(),
              StationBlobError::Corrupt);
}

/// An FM station comes back with its frequency, name and key.
// uses-cert: stamp GOLD B419-5BA4-55A9-41AA
TEST(StationBlobCodecTest, RoundTripsAnFmStation)
{
    StationList list;
    ASSERT_TRUE(list.add(fmStation()).has_value());
    expectRoundTrip(list);
}

/// A DAB station comes back with service and component.
// uses-cert: stamp GOLD 782E-2ADE-F516-AF59
TEST(StationBlobCodecTest, RoundTripsADabStationWithServiceAndComponent)
{
    StationList list;
    ASSERT_TRUE(
        list.add(dabStation({channelOf(kDabIndex), kServiceId, kComponentId}))
            .has_value());
    expectRoundTrip(list);
}

/// Missing service and component stay missing, together or one at a time.
// uses-cert: stamp GOLD FB93-F4EE-F250-0743
TEST(StationBlobCodecTest, RoundTripsDabStationsWithoutServiceOrComponent)
{
    StationList list;
    ASSERT_TRUE(list.add(dabStation({channelOf(kLowestDabIndex)})).has_value());
    ASSERT_TRUE(
        list.add(dabStation({channelOf(kHighestDabIndex), kServiceId}))
            .has_value());
    ASSERT_TRUE(
        list.add(dabStation({channelOf(kDabIndex), std::nullopt, kComponentId}))
            .has_value());
    expectRoundTrip(list);
}

/// Flags, band and name length that encode never writes are refused.
// uses-cert: stamp GOLD 2380-2B61-4663-A642
TEST(StationBlobCodecTest, RefusesFieldsThatEncodeNeverWrites)
{
    for (const std::size_t offset :
         {svc::kStationBandOffset, svc::kStationHasSidOffset,
          svc::kStationHasCidOffset, svc::kStationHasSlotOffset}) {
        expectCorrupt(patched(offset, kUnknownFlag));
    }
    expectCorrupt(patched(svc::kStationNameLengthOffset, kNameLengthTooLong));
    expectCorrupt(patched(svc::kStationHasSidOffset, 1));
    expectCorrupt(patched(svc::kStationHasCidOffset, 1));
}

/// Values outside the limits of a station are refused, also when the DAB
/// index would be valid once shortened to a byte.
// uses-cert: stamp GOLD 3147-E23A-5D89-59CE
TEST(StationBlobCodecTest, RefusesValuesOutsideTheLimits)
{
    expectCorrupt(patched(svc::kStationTargetOffset, 1));
    expectCorrupt(patched(svc::kStationSlotOffset, kSlotAboveRange));
    expectCorrupt(patched(svc::kStationNameLengthOffset, 0));
    StationList list;
    ASSERT_TRUE(list.add(dabStation({channelOf(kDabIndex)})).has_value());
    auto bytes = StationBlobCodec::encode(list);
    const std::size_t target =
        svc::kStationBlobHeaderBytes + svc::kStationTargetOffset;
    bytes[target] = kDabIndexAboveRange;
    expectCorrupt(resealed(bytes));
    bytes[target] = kDabIndex;
    bytes[target + 1] = 1;
    expectCorrupt(resealed(bytes));
}

/// A good first record does not save a blob with a bad or repeated second.
// uses-cert: stamp GOLD 8BD7-DCEF-98E3-F842
TEST(StationBlobCodecTest, NeverReturnsPartOfAList)
{
    auto bytes = encodedFm();
    const std::vector<std::uint8_t> record(
        bytes.begin() + svc::kStationBlobHeaderBytes,
        bytes.end() - svc::kStationBlobWordBytes);
    bytes[svc::kStationBlobCountOffset] = 2;
    bytes.insert(bytes.end() - svc::kStationBlobWordBytes, record.begin(),
                 record.end());
    expectCorrupt(resealed(bytes));
}

/// Twenty stations with names of 32 bytes come back in their order.
// uses-cert: stamp GOLD 5CDC-083C-A7B4-A9D1
TEST(StationBlobCodecTest, RoundTripsAFullListOfLongestNames)
{
    StationList list;
    for (std::size_t number = 0; number < kListCapacity; ++number) {
        ASSERT_TRUE(list.add(longNamed(number)).has_value());
    }
    expectRoundTrip(list);
    EXPECT_EQ(StationBlobCodec::encode(list).size(),
              kEmptyBlobBytes + kListCapacity * svc::kStationRecordBytes);
}
