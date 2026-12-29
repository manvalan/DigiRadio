// uses-cert: stamp-file GOLD CB05-C3BC-8A0C-3DAD
/// @file
/// Host tests of the signal port over the health of the radio.

#include <gtest/gtest.h>

#include "../radio_core/fake_radio_health_source.hpp"
#include "../radio_core/fake_radio_time.hpp"
#include "../radio_core/health_test_constants.hpp"
#include "../radio_core/service_fakes.hpp"
#include "../radio_core/tune_commands.hpp"
#include "radio/tune_stamp_box.hpp"
#include "radio_api/signal_meter_adapter.hpp"
#include "signal_meter_values.hpp"

namespace {

// uses-cert: stamp GOLD B7F7-FFA7-3210-38E1
struct Rig {
    radio_test::FakeRadioHealthSource source;
    radio_test::FakeAnalog analog;
    radio_test::FakeRadioTime time;
    radio::TuneStampBox tunes{time};
    radio_api::SignalMeterAdapter adapter{source, analog, tunes};

    // uses-cert: stamp GOLD 454F-FAEA-B890-380F
    Rig() { source.value.chip.run = radio::ChipRun::Booted; }

    /// Puts an FM measure on air.
    // uses-cert: stamp GOLD 355F-B2A7-50DD-631F
    void onFm(std::int8_t snr, std::int8_t rssi,
              radio::SignalValidity validity = radio::SignalValidity::Valid)
    {
        source.value.chip.band = radio::Band::Fm;
        source.value.fm = radio::FmSignal{};
        source.value.fm->snr = core::Level<core::dB>{snr};
        source.value.fm->rssi.dbuv = rssi;
        source.value.fm->validity = validity;
    }

    /// Puts a DAB measure on air.
    // uses-cert: stamp GOLD 9B12-FE1B-5976-8AD8
    void onDab(const radio_test::DabScoreCase& given)
    {
        source.value.chip.band = radio::Band::Dab;
        source.value.dab = radio::DabSignal{};
        source.value.dab->fic.quality =
            core::Ratio<core::percent>{given.fic};
        source.value.dab->levels.cnr = core::Level<core::dB>{given.cnr};
        source.value.dab->lock.acquisition = radio::Acquisition::Acquired;
    }
};

// uses-cert: stamp GOLD 543E-A5AA-596F-1E82
TEST(SignalMeterAdapter, ScoresTheEndsOfTheRangesOfFm)
{
    Rig rig;
    for (const auto& given : radio_test::kFmScoreCases) {
        rig.onFm(given.snr, given.rssi);

        const auto view = rig.adapter.quality();

        ASSERT_TRUE(view);
        EXPECT_EQ(view->score.quality.value(), given.score);
        EXPECT_EQ(view->lock, api::SignalLock::Locked);
    }
}

// uses-cert: stamp GOLD A879-4A20-2415-5DC4
TEST(SignalMeterAdapter, CapsAnFmStationNotLocked)
{
    Rig rig;
    rig.onFm(radio_test::kCappedSnr, radio_test::kCappedRssi,
             radio::SignalValidity::Invalid);

    const auto view = rig.adapter.quality();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->score.quality.value(), radio_test::kUnlockedScore);
    EXPECT_EQ(view->score.grade, api::SignalGrade::Poor);
    EXPECT_EQ(view->strength.level->value(), radio_test::kCappedRssi);
    EXPECT_EQ(view->strength.snr->value(), radio_test::kCappedSnr);
}

// uses-cert: stamp GOLD 6FAB-A2E8-0F6E-EF5D
TEST(SignalMeterAdapter, GradesDabAtEveryFloor)
{
    Rig rig;
    for (const auto& given : radio_test::kDabScoreCases) {
        rig.onDab(given);

        const auto view = rig.adapter.quality();

        ASSERT_TRUE(view);
        EXPECT_EQ(view->score.quality.value(), given.score);
        EXPECT_EQ(view->score.grade, given.grade);
    }
}

// uses-cert: stamp GOLD 4511-7208-43B3-7F80
TEST(SignalMeterAdapter, ScoresNothingForDabNotAcquired)
{
    Rig rig;
    rig.onDab(radio_test::kDabScoreCases[0]);
    rig.source.value.dab->lock.acquisition = radio::Acquisition::Searching;
    rig.source.value.dab->fic.errorCount = radio_test::kFibErrorCount;
    rig.source.value.dab->fic.errors = true;

    const auto view = rig.adapter.quality();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->score.quality.value(), 0);
    EXPECT_EQ(view->dab.fibErrors, radio_test::kFibErrorCount);
    EXPECT_EQ(view->dab.fic, api::FicState::Unreadable);
}

// uses-cert: stamp GOLD 5D0D-A8D2-8543-647F
TEST(SignalMeterAdapter, SaysAnalogOff)
{
    Rig rig;
    rig.analog.on = false;

    EXPECT_EQ(rig.adapter.quality().error(), api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD BD62-BFE5-B7D8-FBD9
TEST(SignalMeterAdapter, SaysNotBootedAndNoMeasure)
{
    Rig rig;

    EXPECT_EQ(rig.adapter.quality().error(), api::PortFailure::Unavailable);
    rig.source.value.chip.run = radio::ChipRun::NotBooted;
    EXPECT_EQ(rig.adapter.quality().error(), api::PortFailure::NotBooted);
}

/// R10: before any tune the signal has no tune.
// uses-cert: stamp GOLD 41E5-717F-8F95-B494
TEST(SignalMeterAdapter, HasNoTuneBeforeAnyTune)
{
    Rig rig;
    rig.onFm(radio_test::kCappedSnr, radio_test::kCappedRssi);

    const auto view = rig.adapter.quality();

    ASSERT_TRUE(view);
    EXPECT_FALSE(view->tune.has_value());
}

/// R10: an FM tune with the automatic capacitor, and its growing age.
// uses-cert: stamp GOLD 3719-2BB7-36F4-7488
TEST(SignalMeterAdapter, GivesTheAutomaticCapacitorAndTheAgeOfTheTune)
{
    Rig rig;
    rig.onFm(radio_test::kCappedSnr, radio_test::kCappedRssi);
    rig.tunes.note(radio_test::automaticFmTune(), {});
    rig.time.wait(radio_test::kSampleBootTime);

    const auto view = rig.adapter.quality();

    ASSERT_TRUE(view && view->tune.has_value());
    EXPECT_FALSE(view->tune->antcap.has_value());
    EXPECT_EQ(view->tune->since, radio_test::kSampleBootTime);
}

/// R10: a forced capacitor is given as its step.
// uses-cert: stamp GOLD 7B9A-5786-2162-5774
TEST(SignalMeterAdapter, GivesTheStepOfAForcedCapacitor)
{
    Rig rig;
    const radio_test::DabScoreCase given = radio_test::kDabScoreCases[0];
    rig.onDab(given);
    rig.tunes.note(radio_test::forcedDabTune(), {});

    const auto view = rig.adapter.quality();

    ASSERT_TRUE(view && view->tune.has_value());
    EXPECT_EQ(view->tune->antcap, radio_test::kDabForcedAntCap);
    EXPECT_EQ(view->tune->since.value(), 0);
}

}  // namespace
