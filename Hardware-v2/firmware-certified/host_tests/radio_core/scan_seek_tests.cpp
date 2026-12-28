// uses-cert: stamp-file GOLD C6A3-FCE6-F57B-41E0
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
// uses-cert: stamp GOLD 3F5B-EC8D-FE00-5A41
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD 2288-8526-502F-899C
    Rig()
    {
        band.air(radio_test::kLowStation);
        band.air(radio_test::kMidStation);
        band.air(radio_test::kHighStation);
    }

    /// The frequency of the station the seek ended on, in kHz.
    // uses-cert: stamp GOLD 83C9-A83F-B12B-13BF
    std::int32_t reached() const
    {
        return station(0)->frequency.frequency().value();
    }
};

// uses-cert: stamp GOLD 3567-C9C7-FFD1-225D
TEST(ScanSeek, stopsOnTheNextStation)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.reached(), radio_test::kLowStationKhz);
}

/// R10: the station the seek stays on is a tune the radio made by itself.
// uses-cert: stamp GOLD 9985-60CB-6B49-64A6
TEST(ScanSeek, theStationItStaysOnIsATuneOfTheRadio)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.base.service.publications().selfTunes, 1U);
}

/// R10: a seek that finds nothing from a chip that played nothing tunes
/// nothing back.
// uses-cert: stamp GOLD 7D3F-FF8C-AC7E-89FB
TEST(ScanSeek, aFailedSeekWithNothingBeforeTunesNothing)
{
    radio_test::ScanServiceRig rig;
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.base.service.publications().selfTunes, 0U);
}

// uses-cert: stamp GOLD 178B-1533-C296-7B42
TEST(ScanSeek, goesOnFromTheTunedStation)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeekUp));
    rig.runToEnd();
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.reached(), radio_test::kMidStationKhz);
}

// uses-cert: stamp GOLD 77DB-6D49-C581-D9A5
TEST(ScanSeek, failsOnAnEmptyBand)
{
    radio_test::ScanServiceRig rig;
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

// uses-cert: stamp GOLD 8996-003F-52C3-6981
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

// uses-cert: stamp GOLD 420F-1C11-6B41-4F00
TEST(ScanSeek, startsFmFromDab)
{
    Rig rig;
    static_cast<void>(rig.give(radio::command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.start(kSeekUp));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Fm);
}

// uses-cert: stamp GOLD 1740-7506-7B81-B20F
TEST(ScanSeek, givesWayToATuneOfTheUser)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    ASSERT_TRUE(rig.start(kSeekUp));

    const auto tuned = rig.give(radio::command::Boot{radio::Band::Fm});

    EXPECT_TRUE(tuned.outcome);
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    // The user took the radio: it tuned nothing back by itself.
    EXPECT_EQ(rig.base.service.publications().selfTunes, 0U);
}

// uses-cert: stamp GOLD 4012-882F-3198-1B12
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

// uses-cert: stamp GOLD 1E95-468D-F46D-AEEA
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

// uses-cert: stamp GOLD 0A62-EC5A-B2FA-B69A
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
