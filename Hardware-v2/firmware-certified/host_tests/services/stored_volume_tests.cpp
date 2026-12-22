// uses-cert: stamp-file GOLD 8FED-66CA-9724-4A8E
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

// uses-cert: stamp GOLD 7533-9815-AC11-CAA2
TEST(StoredVolume, IsWrittenInTenthsLowByteFirst)
{
    Bytes bytes;
    svc::appendVolume(bytes, kTenthsVolume);
    EXPECT_EQ(bytes, (Bytes{kTenthsLowByte, kTenthsHighByte}));
}

// uses-cert: stamp GOLD 9606-0819-9CE8-5F23
TEST(StoredVolume, IsReadBackFromItsOffset)
{
    const Bytes tenths{kBefore, kTenthsLowByte, kTenthsHighByte};
    EXPECT_EQ(svc::readVolume(tenths, 1), kTenthsVolume);
    const Bytes loudest{kLoudestLowByte, 0};
    EXPECT_EQ(svc::readVolume(loudest, 0), kLoudestVolume);
}

// uses-cert: stamp GOLD BB5A-04BD-611A-99F9
TEST(StoredVolume, OutsideTheRangeIsNothing)
{
    const Bytes bytes{kAboveRangeLowByte, 0};
    EXPECT_FALSE(svc::readVolume(bytes, 0));
}

// uses-cert: stamp GOLD 6B0C-4818-211B-3195
TEST(StoredVolume, AWholeDecibelByteIsWidenedInPlace)
{
    const Bytes old{kBefore, kOldVolumeByte, kAfter};
    EXPECT_EQ(svc::withWideVolume(old, 1),
              (Bytes{kBefore, kWidenedLowByte, kWidenedHighByte, kAfter}));
}

}  // namespace
