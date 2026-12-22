// uses-cert: stamp-file GOLD 7DE8-2645-3EB3-598B
/// @file
/// Host tests of the signal port over the health of the radio.

#include <gtest/gtest.h>

#include "../radio_core/fake_radio_health_source.hpp"
#include "../radio_core/service_fakes.hpp"
#include "radio_api/signal_meter_adapter.hpp"
#include "signal_meter_values.hpp"

namespace {

// uses-cert: stamp GOLD CA8E-9285-0EC4-FEF5
struct Rig {
    radio_test::FakeRadioHealthSource source;
    radio_test::FakeAnalog analog;
    radio_api::SignalMeterAdapter adapter{source, analog};

    // uses-cert: stamp GOLD EDCC-99DE-85C5-5E91
    Rig() { source.value.chip.run = radio::ChipRun::Booted; }

    /// Puts an FM measure on air.
    // uses-cert: stamp GOLD 1464-76B2-1133-D4CF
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
    // uses-cert: stamp GOLD 2A17-929E-8EA8-EE25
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

// uses-cert: stamp GOLD 8E42-362D-9A3D-6042
TEST(SignalMeterAdapter, ScoresTheEndsOfTheRangesOfFm)
{
    Rig rig;
    for (const auto& given : radio_test::kFmScoreCases) {
        rig.onFm(given.snr, given.rssi);

        const auto view = rig.adapter.quality();

        ASSERT_TRUE(view);
        EXPECT_EQ(view->quality.value(), given.score);
        EXPECT_EQ(view->lock, api::SignalLock::Locked);
    }
}

// uses-cert: stamp GOLD 02D1-426B-2012-5688
TEST(SignalMeterAdapter, CapsAnFmStationNotLocked)
{
    Rig rig;
    rig.onFm(radio_test::kCappedSnr, radio_test::kCappedRssi,
             radio::SignalValidity::Invalid);

    const auto view = rig.adapter.quality();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->quality.value(), radio_test::kUnlockedScore);
    EXPECT_EQ(view->grade, api::SignalGrade::Poor);
    EXPECT_EQ(view->level->value(), radio_test::kCappedRssi);
    EXPECT_EQ(view->snr->value(), radio_test::kCappedSnr);
}

// uses-cert: stamp GOLD F336-9141-D7B5-2AD9
TEST(SignalMeterAdapter, GradesDabAtEveryFloor)
{
    Rig rig;
    for (const auto& given : radio_test::kDabScoreCases) {
        rig.onDab(given);

        const auto view = rig.adapter.quality();

        ASSERT_TRUE(view);
        EXPECT_EQ(view->quality.value(), given.score);
        EXPECT_EQ(view->grade, given.grade);
    }
}

// uses-cert: stamp GOLD 1216-0576-11DD-173B
TEST(SignalMeterAdapter, ScoresNothingForDabNotAcquired)
{
    Rig rig;
    rig.onDab(radio_test::kDabScoreCases[0]);
    rig.source.value.dab->lock.acquisition = radio::Acquisition::Searching;
    rig.source.value.dab->fic.errorCount = radio_test::kFibErrorCount;
    rig.source.value.dab->fic.errors = true;

    const auto view = rig.adapter.quality();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->quality.value(), 0);
    EXPECT_EQ(view->dab.fibErrors, radio_test::kFibErrorCount);
    EXPECT_EQ(view->dab.fic, api::FicState::Unreadable);
}

// uses-cert: stamp GOLD 8F5A-8410-25F5-7803
TEST(SignalMeterAdapter, SaysAnalogOff)
{
    Rig rig;
    rig.analog.on = false;

    EXPECT_EQ(rig.adapter.quality().error(), api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD E717-0703-4922-68FB
TEST(SignalMeterAdapter, SaysNotBootedAndNoMeasure)
{
    Rig rig;

    EXPECT_EQ(rig.adapter.quality().error(), api::PortFailure::Unavailable);
    rig.source.value.chip.run = radio::ChipRun::NotBooted;
    EXPECT_EQ(rig.adapter.quality().error(), api::PortFailure::NotBooted);
}

}  // namespace
