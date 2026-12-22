// uses-cert: stamp-file GOLD 154F-8D70-5EDC-67AE
/// @file
/// Host tests of the seek, from the command to the published data.

#include <gtest/gtest.h>

#include <algorithm>

#include "scan_service_rig.hpp"

namespace {

using radio::ScanState;

/// A seek up.
constexpr radio::ScanRequest kSeekUp{.kind = radio::ScanKind::Seek};

/// A rig with three stations.
// uses-cert: stamp GOLD FEF1-F78E-4518-A695
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD E232-8B9E-4A36-41FC
    Rig()
    {
        band.air(radio_test::kLowStation);
        band.air(radio_test::kMidStation);
        band.air(radio_test::kHighStation);
    }

    /// The frequency of the station the seek ended on, in kHz.
    // uses-cert: stamp GOLD CEE1-F790-1B04-A25D
    std::int32_t reached() const
    {
        return station(0)->frequency.frequency().value();
    }
};

// uses-cert: stamp GOLD 35F9-4B22-228B-00A7
TEST(ScanSeek, stopsOnTheNextStation)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.reached(), radio_test::kLowStationKhz);
}

// uses-cert: stamp GOLD 866D-A1EC-0BEB-772D
TEST(ScanSeek, goesOnFromTheTunedStation)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeekUp));
    rig.runToEnd();
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.reached(), radio_test::kMidStationKhz);
}

// uses-cert: stamp GOLD 7719-79A6-D4D0-ACDE
TEST(ScanSeek, failsOnAnEmptyBand)
{
    radio_test::ScanServiceRig rig;
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

// uses-cert: stamp GOLD 8D46-2A34-A55D-0F8E
TEST(ScanSeek, abortsWhenItsTimeEnds)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    auto request = kSeekUp;
    request.budget = radio_test::kShortBudget;
    ASSERT_TRUE(rig.start(request));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_TRUE(rig.band.reachedStc());
}

// uses-cert: stamp GOLD 916A-BB0C-7FEB-D98C
TEST(ScanSeek, startsFmFromDab)
{
    Rig rig;
    static_cast<void>(rig.give(radio::command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Fm);
}

// uses-cert: stamp GOLD 11F1-27B7-C815-D786
TEST(ScanSeek, givesWayToATuneOfTheUser)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    ASSERT_TRUE(rig.start(kSeekUp));

    const auto tuned = rig.give(radio::command::Boot{radio::Band::Fm});

    EXPECT_TRUE(tuned.outcome);
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

// uses-cert: stamp GOLD 3AFC-EB94-0F9D-22FD
TEST(ScanSeek, refusesASecondOperationAndACalibration)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    ASSERT_TRUE(rig.start(kSeekUp));

    EXPECT_EQ(rig.start(kSeekUp).error(), radio::RadioError::Busy);
    const auto calibration = rig.give(radio::command::Calibration{
        radio::command::ApplyCrystal{}});
    EXPECT_EQ(calibration.outcome.error(), radio::RadioError::Busy);
    EXPECT_TRUE(calibration.calibration.has_value());
}

// uses-cert: stamp GOLD 8AFB-1898-8B0F-2446
TEST(ScanSeek, endsWithoutTheBusWhenTheAnalogSideDrops)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    ASSERT_TRUE(rig.start(kSeekUp));
    rig.base.seams.analog.on = false;
    const auto before = rig.base.chip.transfers();

    const auto turn = rig.give(radio::command::AdvanceScan{});

    EXPECT_EQ(turn.outcome.error(), radio::RadioError::AnalogOff);
    EXPECT_EQ(rig.base.chip.transfers(), before);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

// uses-cert: stamp GOLD BFC0-0ABA-287D-69DA
TEST(ScanSeek, endsWhenTheChipIsShutDown)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    ASSERT_TRUE(rig.start(kSeekUp));

    EXPECT_TRUE(rig.give(radio::command::Shutdown{}).outcome);

    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

}  // namespace
