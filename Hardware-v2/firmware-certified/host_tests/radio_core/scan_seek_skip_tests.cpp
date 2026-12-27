// uses-cert: stamp-file GOLD 18BC-EEE9-1138-0C9E
/// @file
/// Q6 of ricezione-v0.14.3.md (R8): a command the chip refuses during a
/// seek skips its point, as in the full scan, and the seek goes on from
/// the next one in the same way; before, any refusal ended the seek.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "fm_fault_band.hpp"
#include "radio/fm_constants.hpp"

namespace {

using radio::ScanState;

/// A seek up.
constexpr radio::ScanRequest kSeekUp{.kind = radio::ScanKind::Seek};

/// Low, middle and high station on the air.
// uses-cert: stamp GOLD 539C-3489-36FF-7208
void airThree(radio_test::ScanServiceRig& rig)
{
    rig.band.air(radio_test::kLowStation);
    rig.band.air(radio_test::kMidStation);
    rig.band.air(radio_test::kHighStation);
}

/// Seeks up to the end of the operation.
// uses-cert: stamp GOLD 3D0D-35B1-2F56-AE20
std::size_t seekUp(radio_test::ScanServiceRig& rig)
{
    EXPECT_TRUE(rig.start(kSeekUp));
    return rig.runToEnd();
}

/// Stations from kLowStation to the top of the band, whose second look
/// the chip refuses: on a slow band the first look sees the seek going,
/// the second is refused.
// uses-cert: stamp GOLD 7323-A7DE-3C3C-B391
std::size_t airRefusingSecondLooks(radio_test::ScanServiceRig& rig)
{
    std::size_t count = 0;
    for (std::size_t units = radio_test::kLowStation;
         units <= radio_test::kBandTopUnits;
         units += radio_test::kApartUnits) {
        const auto channel = static_cast<std::uint16_t>(units);
        rig.band.air(channel);
        rig.faults.refuseAfter({radio_test::kBandRsqOp, channel, 1});
        ++count;
    }
    return count;
}

/// R8: FM_SEEK_START refused where the chip stands: the seek starts again
/// and stops on the next station; the fault is in the tally.
// uses-cert: stamp GOLD 5328-153D-B92A-DD76
TEST(SeekSkip, aRefusedSeekStartIsSkippedAndTheSeekGoesOn)
{
    radio_test::ScanServiceRig rig;
    airThree(rig);
    rig.faults.refuseOnce(radio_test::kBandSeekOp, radio_test::kLowStation);

    seekUp(rig);

    EXPECT_EQ(rig.faults.given(), 1U);
    EXPECT_EQ(rig.report().state, ScanState::Done);
    ASSERT_EQ(rig.listed(), 1U);
    EXPECT_EQ(rig.khzAt(0), radio_test::kMidStationKhz);
    EXPECT_EQ(rig.report().tally.skipped, 1U);
    const auto fault = rig.report().tally.fault;
    ASSERT_TRUE(fault.has_value());
    EXPECT_EQ(fault->frequency.value(), radio::kFmBandBottomKhz);
    EXPECT_EQ(fault->command, radio::kOpFmSeekStart);
    EXPECT_EQ(fault->error, radio::RadioError::CommandRejected);
}

/// R8: the look at the seek (FM_RSQ_STATUS) refused: the point is skipped.
// uses-cert: stamp GOLD 3CAA-04C3-83D7-42CA
TEST(SeekSkip, aRefusedLookIsSkippedAndTheSeekGoesOn)
{
    radio_test::ScanServiceRig rig;
    airThree(rig);
    rig.faults.refuseOnce(radio_test::kBandRsqOp, radio_test::kLowStation);

    seekUp(rig);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    ASSERT_EQ(rig.listed(), 1U);
    EXPECT_EQ(rig.khzAt(0), radio_test::kMidStationKhz);
    const auto fault = rig.report().tally.fault;
    ASSERT_TRUE(fault.has_value());
    EXPECT_EQ(fault->command, radio::kOpFmRsqStatus);
}

/// R8: the limit of refusals in a row ends the seek with its error.
// uses-cert: stamp GOLD 327F-250E-AECD-F169
TEST(SeekSkip, theLimitOfRefusalsInARowEndsTheSeek)
{
    radio_test::ScanServiceRig rig;
    radio_test::airRefusingLooks(rig, radio::kScanFailuresInARow + 1);

    seekUp(rig);

    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.faults.given(), radio::kScanFailuresInARow);
    EXPECT_EQ(rig.report().tally.skipped, radio::kScanFailuresInARow);
}

/// R8: a bus that fails ends the seek at once, with no point skipped.
// uses-cert: stamp GOLD F442-3438-702E-9412
TEST(SeekSkip, aLostBusEndsTheSeekAtOnce)
{
    radio_test::ScanServiceRig rig;
    airThree(rig);
    rig.band.slowDown(radio_test::kSlowLooks);
    ASSERT_TRUE(rig.start(kSeekUp));
    rig.base.chip.breakBus();

    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.report().tally.skipped, 0U);
}

/// Condition 2 of the approval: refusals that alternate with readings
/// never end the row, yet the seek ends after one round of the band,
/// before it reaches again a station it passed.
// uses-cert: stamp GOLD 674E-F765-25F8-7D80
TEST(SeekSkip, alternatingRefusalsEndTheSeekWithinOneRound)
{
    radio_test::ScanServiceRig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    const std::size_t stations = airRefusingSecondLooks(rig);

    const std::size_t turns = seekUp(rig);

    EXPECT_LT(turns, radio_test::kMostTurns);
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.faults.given(), stations);
    EXPECT_GT(stations, radio::kScanFailuresInARow);
    EXPECT_EQ(rig.listed(), 0U);
}

}  // namespace
