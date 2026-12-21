// uses-cert: stamp-file GOLD 2A48-5523-348C-3F0E
/// @file
/// Tests of the stored form of the station list.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "station_test_constants.hpp"
#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_list.hpp"

namespace {

using namespace station_test;
using svc::StationBlobCodec;
using svc::StationBlobError;
using svc::StationList;

/// An FM station with a preset key.
// uses-cert: stamp GOLD DDEC-6270-1FE3-AD0D
svc::Station fmStation()
{
    return *svc::Station::fm(kHighestFmKhz, *svc::StationName::create(kName),
                             *svc::PresetSlot::create(kHighestSlot));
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
