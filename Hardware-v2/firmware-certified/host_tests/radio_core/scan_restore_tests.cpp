// uses-cert: stamp-file GOLD B683-541D-C1C5-4C6B
/// @file
/// Host tests of the silence of a scan and of what comes back after it.

#include <gtest/gtest.h>

#include <algorithm>
#include <span>

#include "boot_test_constants.hpp"
#include "fake_dab_band.hpp"
#include "radio/scan_constants.hpp"
#include "scan_service_rig.hpp"

namespace {

constexpr radio::ScanRequest kFull{.kind = radio::ScanKind::Full};
constexpr radio::ScanRequest kSeek{.kind = radio::ScanKind::Seek};
constexpr radio::ScanRequest kDabFull{.kind = radio::ScanKind::Full,
                                      .band = radio::Band::Dab};

/// A rig that listens to the middle station.
// uses-cert: stamp GOLD 2F88-D28A-8A31-A923
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD 7663-75E3-1E4D-61E2
    explicit Rig(radio_test::StoreSetup setup = radio_test::StoreSetup::Good)
        : ScanServiceRig(setup)
    {
        base.chip.replies().air().dab = &dab;
        band.air(radio_test::kLowStation);
        band.air(radio_test::kMidStation);
        const auto mid = radio::FmFrequency::make(
            core::Frequency<core::kHz>{radio_test::kMidStationKhz});
        static_cast<void>(give(
            radio::command::TuneFm{*mid, radio::TuneOrigin::Person}));
        atBoot = band.mutes().size();
    }

    /// Whether AUDIO_MUTE was set, then cleared, since the boot.
    // uses-cert: stamp GOLD 9C9C-6A81-3DE7-1B3D
    bool silencedAndGaveBack() const
    {
        return radio_test::mutedThenUnmuted(band, atBoot);
    }

    /// The chip boots (POWER_UP) since the rig was made.
    // uses-cert: stamp GOLD 2422-7033-CABB-A59F
    std::size_t boots() const
    {
        return static_cast<std::size_t>(std::ranges::count(
            base.opcodes(), radio_test::kSeenPowerUp));
    }

    /// Values written by the boot.
    std::size_t atBoot = 0;
    radio_test::FakeDabBand dab;
};

// uses-cert: stamp GOLD 5B0B-BB7E-F360-1482
TEST(ScanRestore, mutesAScanAndTunesTheStationBack)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kFull));

    rig.runToEnd();

    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(rig.silencedAndGaveBack());
    // R10: the return to the station is a tune the radio made by itself.
    EXPECT_EQ(rig.base.service.publications().selfTunes, 1U);
}

// uses-cert: stamp GOLD 7636-D4A1-2DFF-E509
TEST(ScanRestore, comesBackFromDabToFm)
{
    Rig rig;
    auto request = kFull;
    request.band = radio::Band::Dab;
    ASSERT_TRUE(rig.start(request));

    rig.runToEnd();

    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Fm);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
}

// uses-cert: stamp GOLD 0FE7-D1E1-9860-481A
TEST(ScanRestore, givesBackWhenCancelled)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kFull));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    static_cast<void>(rig.give(radio::command::CancelScan{}));

    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(rig.silencedAndGaveBack());
}

// uses-cert: stamp GOLD 8591-5212-4BCA-E9C6
TEST(ScanRestore, tunesTheStationBackWhenASeekRunsOutOfTime)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    auto request = kSeek;
    request.budget = radio_test::kShortBudget;
    ASSERT_TRUE(rig.start(request));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_EQ(rig.band.mutes().size(), rig.atBoot);
}

// uses-cert: stamp GOLD A7AD-2624-E6C2-DD2E
TEST(ScanRestore, staysOnTheStationOfASeek)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeek));

    rig.runToEnd();

    EXPECT_EQ(rig.band.tuned(), radio_test::kLowStation);
}

/// Z08: a Find that finds its station stays on it, as a seek does, and
/// the radio tuned it by itself (R10): it does not go back to the station
/// of before.
// uses-cert: stamp GOLD E6E5-3395-0EB2-3FBC
TEST(ScanRestore, staysOnTheStationAFindFinds)
{
    Rig rig;
    rig.band.air(radio_test::kHighStation);
    rig.names.tell(radio_test::kHighStation, radio_test::kHighName);
    ASSERT_TRUE(rig.start(
        {.kind = radio::ScanKind::Find,
         .name = radio::StationText::fitted(radio_test::kHighName)}));

    rig.runToEnd();

    ASSERT_TRUE(rig.report().tally.match.has_value());
    EXPECT_EQ(rig.band.tuned(), radio_test::kHighStation);
    EXPECT_EQ(rig.base.service.publications().selfTunes, 1U);
}

/// A scan on the other band answers before the chip changes band: the
/// first turn boots DAB, not the start (the 409 timeout of the curve).
// uses-cert: stamp GOLD 6212-6F0A-541B-D39C
TEST(ScanPrepare, startsBeforeTheBandChanges)
{
    Rig rig;
    const std::size_t before = rig.boots();
    ASSERT_TRUE(rig.start(kDabFull));
    EXPECT_EQ(rig.boots(), before);
    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Fm);
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Running);

    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    EXPECT_EQ(rig.boots(), before + 1);
    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Dab);
}

/// The mute goes to the chip of the new band, after its boot: a boot
/// forgets the mute, so one written before it would leave the scan
/// sounding.
// uses-cert: stamp GOLD CF96-EB95-FB81-55A4
TEST(ScanPrepare, mutesTheChipOfTheNewBand)
{
    Rig rig;
    const std::size_t before = rig.boots();
    ASSERT_TRUE(rig.start(kDabFull));
    EXPECT_EQ(rig.band.mutes().size(), rig.atBoot);

    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    EXPECT_EQ(rig.boots(), before + 1);
    ASSERT_GT(rig.band.mutes().size(), rig.atBoot);
    EXPECT_EQ(rig.band.mutes().back(), radio_test::kMutedThenUnmuted.front());
}

/// A band that does not boot ends the job as failed, and what played
/// comes back.
// uses-cert: stamp GOLD 48FC-F412-F15D-E86A
TEST(ScanPrepare, aFailedBandChangeFailsAndGivesBack)
{
    Rig rig{radio_test::StoreSetup::BadDab};
    ASSERT_TRUE(rig.start(kDabFull));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);
    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Fm);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_EQ(rig.base.service.publications().selfTunes, 1U);
    // No mute goes to a chip that did not boot (Verifica 3, PR 374, S06).
    EXPECT_EQ(radio_test::mutingsSince(rig.band, rig.atBoot), 0U);
}

/// The band that does not boot is the fault of the job: its error, on no
/// channel and with no command of the chip (Verifica 1, PR 374: without
/// it the views read a cancel).
// uses-cert: stamp GOLD 6228-C8FE-F000-22CD
TEST(ScanPrepare, aFailedBandChangeIsTheFaultOfTheJob)
{
    Rig rig{radio_test::StoreSetup::BadDab};
    ASSERT_TRUE(rig.start(kDabFull));

    rig.runToEnd();

    const auto fault = rig.report().tally.fault;
    ASSERT_TRUE(fault.has_value());
    EXPECT_EQ(fault->error, radio::RadioError::ImageCorrupt);
    EXPECT_EQ(fault->frequency.value(), 0);
    EXPECT_EQ(fault->command, radio::kBandChangeFaultCommand);
}

/// A cancel before the first turn ends the job without a band change and
/// gives back what played.
// uses-cert: stamp GOLD 73CA-918F-F28A-58A6
TEST(ScanPrepare, aCancelWhilePreparingGivesBack)
{
    Rig rig;
    const std::size_t before = rig.boots();
    ASSERT_TRUE(rig.start(kDabFull));

    static_cast<void>(rig.give(radio::command::CancelScan{}));
    rig.runToEnd();

    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);
    EXPECT_EQ(rig.boots(), before);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_EQ(rig.base.service.publications().selfTunes, 1U);
}

/// A tune of the user while preparing takes over: no band change after.
// uses-cert: stamp GOLD 6509-85A0-BF03-15EF
TEST(ScanPrepare, aTuneWhilePreparingTakesOver)
{
    Rig rig;
    const std::size_t before = rig.boots();
    ASSERT_TRUE(rig.start(kDabFull));
    const auto low = radio::FmFrequency::make(
        core::Frequency<core::kHz>{radio_test::kLowStationKhz});

    ASSERT_TRUE(rig.give(radio::command::TuneFm{
                             *low, radio::TuneOrigin::Person})
                    .outcome);
    rig.runToEnd();

    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);
    EXPECT_EQ(rig.boots(), before);
    EXPECT_EQ(rig.band.tuned(), radio_test::kLowStation);
}

/// The analog side going off while preparing (update, standby,
/// switch-off) drops the job, and nothing boots DAB when it is back.
// uses-cert: stamp GOLD 68C9-560B-C7D3-8395
TEST(ScanPrepare, thePowerGoingOffWhilePreparingDropsIt)
{
    Rig rig;
    const std::size_t before = rig.boots();
    ASSERT_TRUE(rig.start(kDabFull));
    rig.base.seams.analog.on = false;
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);

    rig.base.seams.analog.on = true;
    rig.base.seams.analog.cycles = rig.base.seams.analog.cycles.next();
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.boots(), before);
}

/// A switch-off of the radio while preparing drops the job.
// uses-cert: stamp GOLD FDB0-80E6-3BC1-D510
TEST(ScanPrepare, aShutdownWhilePreparingDropsIt)
{
    Rig rig;
    const std::size_t before = rig.boots();
    ASSERT_TRUE(rig.start(kDabFull));

    static_cast<void>(rig.give(radio::command::Shutdown{}));
    rig.runToEnd();

    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);
    EXPECT_EQ(rig.boots(), before);
}

/// A seek on FM changes no band: its first seek goes out in its first
/// turn, as before.
// uses-cert: stamp GOLD 9352-3D93-5DFD-21D4
TEST(ScanPrepare, aSeekOnFmSeeksInItsFirstTurn)
{
    Rig rig;
    const auto seeks = [&] {
        return std::ranges::count(rig.base.opcodes(),
                                  radio_test::kBandSeekOp);
    };
    ASSERT_TRUE(rig.start(kSeek));
    EXPECT_EQ(seeks(), 0);

    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    EXPECT_EQ(seeks(), 1);
}

}  // namespace
