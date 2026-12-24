// uses-cert: stamp-file GOLD E035-EF05-5EB3-4692
/// @file
/// Tests of the stored form of the station list.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "typed_values.hpp"
#include "core/crc32.hpp"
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
// uses-cert: stamp GOLD B17B-EC0B-8ACB-C30C
svc::Station fmStation()
{
    return *svc::Station::fm(kHighestFmKhz, *svc::StationName::make(kName),
                             *svc::PresetSlot::make(kHighestSlot));
}

/// The stored form of a list with that FM station.
// uses-cert: stamp GOLD 3C5B-0203-6C4C-6517
std::vector<std::uint8_t> encodedFm()
{
    StationList list;
    EXPECT_TRUE(list.add(fmStation()).has_value());
    return StationBlobCodec::encode(list);
}

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD 6E16-3D21-39F7-DC44
std::vector<std::uint8_t> resealed(std::vector<std::uint8_t> bytes)
{
    const std::size_t body = bytes.size() - svc::kStationBlobWordBytes;
    const std::uint32_t crc = core::crc32({bytes.data(), body});
    for (std::size_t index = 0; index < svc::kStationBlobWordBytes; ++index) {
        bytes[body + index] = static_cast<std::uint8_t>(
            crc >> (index * svc::kStationBlobByteBits));
    }
    return bytes;
}

/// Checks that two stations have the same band, target, name and key.
// uses-cert: stamp GOLD 7213-A95E-076F-8240
void expectSame(const svc::Station& left, const svc::Station& right)
{
    EXPECT_EQ(left.band(), right.band());
    EXPECT_TRUE(left.sameTuneTarget(right));
    EXPECT_EQ(left.name(), right.name());
    EXPECT_EQ(left.presetSlot(), right.presetSlot());
}

/// Encodes the list, decodes the bytes and compares station by station.
// uses-cert: stamp GOLD B2C5-55D7-E11E-7697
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
// uses-cert: stamp GOLD C4E2-340B-6C3A-B639
svc::Station dabStation(svc::DabTarget target)
{
    return *svc::Station::dab(target, *svc::StationName::make(kName));
}

/// The FM blob with one byte of its record replaced, resealed.
// uses-cert: stamp GOLD E052-C399-1559-4D07
std::vector<std::uint8_t> patched(std::size_t offset, std::uint8_t value)
{
    auto bytes = encodedFm();
    bytes[svc::kStationBlobHeaderBytes + offset] = value;
    return resealed(bytes);
}

/// The bytes are refused as corrupt.
// uses-cert: stamp GOLD 87FC-97BC-276A-94BE
void expectCorrupt(const std::vector<std::uint8_t>& bytes)
{
    const auto decoded = StationBlobCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), StationBlobError::Corrupt);
}

/// A different FM station for each number, with the longest name.
// uses-cert: stamp GOLD 0B19-C8C8-2B92-FD0E
svc::Station longNamed(std::size_t number)
{
    const auto offset =
        kListSpacingKhz * static_cast<std::int32_t>(number);
    return *svc::Station::fm(kLowestFmKhz + offset,
                             *svc::StationName::make(kLongestName));
}

}  // namespace

/// An empty list is a version, a count of zero and the CRC-32.
// uses-cert: stamp GOLD 7902-E1EF-DE08-2B7D
TEST(StationBlobCodecTest, EncodesAnEmptyListAsHeaderAndChecksum)
{
    const auto bytes = StationBlobCodec::encode(StationList{});
    ASSERT_EQ(bytes.size(), kEmptyBlobBytes);
    EXPECT_EQ(bytes[svc::kStationBlobVersionOffset], svc::kStationBlobVersion);
    EXPECT_EQ(bytes[svc::kStationBlobCountOffset], 0);
}

/// An FM record has its fields at fixed places.
// uses-cert: stamp GOLD 78DE-AA0A-9A7E-CB3B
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
// uses-cert: stamp GOLD 6298-9FE9-FA78-1EAA
TEST(StationBlobCodecTest, DecodesAnEmptyList)
{
    const auto decoded =
        StationBlobCodec::decode(StationBlobCodec::encode(StationList{}));
    ASSERT_TRUE(decoded.has_value());
    EXPECT_TRUE(decoded->stations().empty());
}

/// Another version is named as such, whatever follows it.
// uses-cert: stamp GOLD EED1-0160-B6EE-A74C
TEST(StationBlobCodecTest, RefusesAnotherVersionBeforeAnythingElse)
{
    const std::vector<std::uint8_t> bytes{kOtherBlobVersion};
    EXPECT_EQ(StationBlobCodec::decode(bytes).error(),
              StationBlobError::UnknownVersion);
    EXPECT_EQ(StationBlobCodec::decode({}).error(), StationBlobError::Corrupt);
}

/// A changed byte no longer matches the CRC-32.
// uses-cert: stamp GOLD 2D41-46B4-7CED-840D
TEST(StationBlobCodecTest, RefusesAWrongChecksum)
{
    auto bytes = StationBlobCodec::encode(StationList{});
    bytes.back() ^= 1;
    EXPECT_EQ(StationBlobCodec::decode(bytes).error(),
              StationBlobError::Corrupt);
}

/// A cut or lengthened blob is refused even with a matching CRC-32.
// uses-cert: stamp GOLD 0F99-9269-77CD-0BD3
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
// uses-cert: stamp GOLD 85EA-FD20-373C-ECA7
TEST(StationBlobCodecTest, RefusesACountAboveCapacity)
{
    std::vector<std::uint8_t> bytes{svc::kStationBlobVersion, kCountAboveList};
    bytes.resize(kEmptyBlobBytes + kCountAboveList * svc::kStationRecordBytes);
    EXPECT_EQ(StationBlobCodec::decode(resealed(bytes)).error(),
              StationBlobError::Corrupt);
}

/// An FM station comes back with its frequency, name and key.
// uses-cert: stamp GOLD 5092-886D-48C5-301A
TEST(StationBlobCodecTest, RoundTripsAnFmStation)
{
    StationList list;
    ASSERT_TRUE(list.add(fmStation()).has_value());
    expectRoundTrip(list);
}

/// A DAB station comes back with service and component.
// uses-cert: stamp GOLD 0ADE-5848-4E64-3FED
TEST(StationBlobCodecTest, RoundTripsADabStationWithServiceAndComponent)
{
    StationList list;
    ASSERT_TRUE(
        list.add(dabStation({channelOf(kDabIndex), kServiceId, kComponentId}))
            .has_value());
    expectRoundTrip(list);
}

/// Missing service and component stay missing, together or one at a time.
// uses-cert: stamp GOLD 0620-84B0-436E-07BB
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
// uses-cert: stamp GOLD 8BBF-107E-8EB9-4A86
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
// uses-cert: stamp GOLD F105-56F1-72F4-C2C3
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
// uses-cert: stamp GOLD EF07-E144-04AF-3BB7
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
// uses-cert: stamp GOLD A749-2B06-0437-01A8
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
