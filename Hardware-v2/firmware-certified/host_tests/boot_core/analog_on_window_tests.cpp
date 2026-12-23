// uses-cert: stamp-file GOLD 16D7-2A40-D51B-9F41
/// @file
/// Host tests of the continuous analog-on time.

#include <gtest/gtest.h>

#include "boot/analog_on_window.hpp"
#include "fakes_io.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

constexpr core::Delay<core::ms> kStart{0};

/// Fixture: a window over a view that is on from the start.
// uses-cert: stamp GOLD 0A15-D758-1B65-B7D1
class AnalogOnWindowTest : public ::testing::Test {
protected:
    /// Reads the view at the instant.
    // uses-cert: stamp GOLD F6D4-B4C9-30EF-110B
    void observeAt(core::Delay<core::ms> now)
    {
        window_.observe(boot::sampleOf(analog_), at(now));
    }

    /// Seconds matured at the instant.
    // uses-cert: stamp GOLD 2752-6992-3613-AD5B
    [[nodiscard]] core::Delay<core::s> maturedAt(
        core::Delay<core::ms> now) const
    {
        return window_.matured(at(now));
    }

    fakes::FakeAnalogView analog_;
    boot::AnalogOnWindow window_;
};

}  // namespace

// uses-cert: stamp GOLD E69E-1870-6748-4569
TEST_F(AnalogOnWindowTest, NothingMaturesBeforeAnyReading)
{
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs), core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD 1ADF-1AA7-24E2-BD79
TEST_F(AnalogOnWindowTest, TheSampleCarriesTheStateAndThePowerOns)
{
    analog_.powerOn();
    const boot::AnalogSample sample = boot::sampleOf(analog_);
    EXPECT_EQ(sample.state, boot::AnalogState::On);
    EXPECT_EQ(sample.powerEpoch, core::PowerEpoch::first().next());
}

// uses-cert: stamp GOLD 56D1-6AD8-A923-4506
TEST_F(AnalogOnWindowTest, WholeSecondsAreCountedWhileOn)
{
    analog_.powerOn();
    observeAt(kStart);
    EXPECT_EQ(maturedAt(boot_test::kJustUnderOneHourMs),
              boot_test::kOneHour - core::Delay<core::s>{1});
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs), boot_test::kOneHour);
}

// uses-cert: stamp GOLD 83EE-6B39-EFF1-72F9
TEST_F(AnalogOnWindowTest, AnOffReadingStartsTheCountAgain)
{
    analog_.powerOn();
    observeAt(kStart);
    analog_.powerOff();
    observeAt(boot_test::kAnalogDropMs);
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs), core::Delay<core::s>{0});
    analog_.powerOn();
    observeAt(boot_test::kAnalogBackMs);
    EXPECT_EQ(maturedAt(boot_test::kRestartedHourMs), boot_test::kOneHour);
}

/// An off and on between two readings is seen by the power epoch.
// uses-cert: stamp GOLD 3B57-539C-412E-933B
TEST_F(AnalogOnWindowTest, AnUnseenPowerCycleStartsTheCountAgain)
{
    analog_.powerOn();
    observeAt(kStart);
    analog_.powerOff();
    analog_.powerOn();
    observeAt(boot_test::kOneHourMs);
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs), core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD 6D62-0D6A-078C-C065
TEST_F(AnalogOnWindowTest, AnInstantBeforeTheStartMaturesNothing)
{
    analog_.powerOn();
    observeAt(boot_test::kOneHourMs);
    EXPECT_EQ(maturedAt(kStart), core::Delay<core::s>{0});
}

/// A restart drops the count; the next reading starts it again.
// uses-cert: stamp GOLD 052E-89B2-F5A3-C3A0
TEST_F(AnalogOnWindowTest, ARestartDropsTheCount)
{
    analog_.powerOn();
    observeAt(kStart);
    window_.restart();
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs).value(), 0);
    observeAt(boot_test::kOneHourMs);
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs).value(), 0);
}
