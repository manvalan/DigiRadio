// uses-cert: stamp-file GOLD 3D30-AE37-DBBF-995F
/// @file
/// Host tests of TEST_GET_RSSI: the bytes, the reply and the reading.

#include <algorithm>

#include <gtest/gtest.h>

#include "radio/test_rssi.hpp"
#include "scan_rig.hpp"
#include "test_rssi_test_constants.hpp"

namespace {

/// The reply parsed from raw bytes the test holds.
template <typename Raw>
// uses-cert: stamp GOLD 1E98-1DFE-7FD7-3293
radio::SiReply replyOf(const Raw& raw)
{
    return radio::SiReply::parse(raw).value();
}

}  // namespace

/// The command has the bytes of AN649.
// uses-cert: stamp GOLD D313-2558-4FF5-51AF
TEST(TestRssi, CommandHasTheDatasheetBytes)
{
    EXPECT_TRUE(std::ranges::equal(radio::testGetRssi().bytes(),
                                   radio_test::kTestRssiBytes));
}

/// RESP4-5 are signed 8.8, low byte first.
// uses-cert: stamp GOLD A648-628F-F1BB-27F4
TEST(TestRssi, ReadsASignedValueLowByteFirst)
{
    const auto rssi =
        radio::parseTestRssi(replyOf(radio_test::kNegativeRssiRead));
    ASSERT_TRUE(rssi.has_value());
    EXPECT_EQ(rssi->q8, radio_test::kNegativeRssiQ8);
}

/// A reply without the two bytes is BadReply.
// uses-cert: stamp GOLD 91EC-B1F4-DA99-924F
TEST(TestRssi, ShortReplyIsBad)
{
    EXPECT_EQ(
        radio::parseTestRssi(replyOf(radio_test::kStatusOnlyRead)).error(),
        radio::RadioError::BadReply);
}

/// On a running DAB chip the reading sends 0xE5 and reads its reply.
// uses-cert: stamp GOLD DD65-C051-0349-3F2E
TEST(TestRssi, ReadsTheTunedChannelOfARunningChip)
{
    radio_test::ScanRig rig;
    ASSERT_TRUE(rig.hardware.band.ensureDabPlan());
    rig.base.chip.replies().answerWith(radio_test::kTestRssiOp,
                                       radio_test::kStrongRssiRead);
    const auto rssi = radio::readTestRssi(rig.hardware.dabLink);
    ASSERT_TRUE(rssi.has_value());
    EXPECT_EQ(rssi->q8, radio_test::kStrongRssiQ8);
}

/// Without a running chip nothing reaches the bus.
// uses-cert: stamp GOLD 2242-1C7D-D915-5479
TEST(TestRssi, WithoutARunningChipUsesNoBus)
{
    radio_test::ScanRig rig;
    const auto before = rig.base.chip.transfers();
    EXPECT_EQ(radio::readTestRssi(rig.hardware.dabLink).error(),
              radio::RadioError::NotBooted);
    EXPECT_EQ(rig.base.chip.transfers(), before);
}
