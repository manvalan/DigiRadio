// uses-cert: stamp-file GOLD 9AF9-687F-CBE9-A6FF
/// @file
/// Tests of the volume as the stored formats spell it.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "stored_volume_test_constants.hpp"
#include "svc/stored_volume.hpp"

namespace {

using namespace svc_test;
using Bytes = std::vector<std::uint8_t>;

// uses-cert: stamp GOLD 312F-D7DA-4F2A-0590
TEST(StoredVolume, IsWrittenInTenthsLowByteFirst)
{
    Bytes bytes;
    svc::appendVolume(bytes, kTenthsVolume);
    EXPECT_EQ(bytes, (Bytes{kTenthsLowByte, kTenthsHighByte}));
}

// uses-cert: stamp GOLD CD98-32F8-3D1D-1C98
TEST(StoredVolume, IsReadBackFromItsOffset)
{
    const Bytes tenths{kBefore, kTenthsLowByte, kTenthsHighByte};
    EXPECT_EQ(svc::readVolume(tenths, 1), kTenthsVolume);
    const Bytes loudest{kLoudestLowByte, 0};
    EXPECT_EQ(svc::readVolume(loudest, 0), kLoudestVolume);
}

// uses-cert: stamp GOLD C3FC-81D3-A347-E665
TEST(StoredVolume, OutsideTheRangeIsNothing)
{
    const Bytes bytes{kAboveRangeLowByte, 0};
    EXPECT_FALSE(svc::readVolume(bytes, 0));
}

// uses-cert: stamp GOLD E1C5-BB2D-32EA-CBD2
TEST(StoredVolume, AWholeDecibelByteIsWidenedInPlace)
{
    const Bytes old{kBefore, kOldVolumeByte, kAfter};
    EXPECT_EQ(svc::withWideVolume(old, 1),
              (Bytes{kBefore, kWidenedLowByte, kWidenedHighByte, kAfter}));
}

}  // namespace
