// uses-cert: stamp-file GOLD 4B66-276B-4ED1-901F
/// @file
/// Tests of the stored form of the station list.
#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "station_test_constants.hpp"
#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_list.hpp"

namespace {

using namespace station_test;
using svc::StationBlobCodec;
using svc::StationList;

}  // namespace

/// An empty list is a version, a count of zero and the CRC-32.
// uses-cert: stamp GOLD 3830-48A8-E2A8-ABA7
TEST(StationBlobCodecTest, EncodesAnEmptyListAsHeaderAndChecksum)
{
    const auto bytes = StationBlobCodec::encode(StationList{});
    ASSERT_EQ(bytes.size(), kEmptyBlobBytes);
    EXPECT_EQ(bytes[svc::kStationBlobVersionOffset], svc::kStationBlobVersion);
    EXPECT_EQ(bytes[svc::kStationBlobCountOffset], 0);
}
