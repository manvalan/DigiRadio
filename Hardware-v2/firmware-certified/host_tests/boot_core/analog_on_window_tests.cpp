// uses-cert: stamp-file GOLD 028B-19F5-5095-5ECE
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
// uses-cert: stamp GOLD 8E5F-2BC9-B145-FAF3
class AnalogOnWindowTest : public ::testing::Test {
protected:
    /// Reads the view at the instant.
    // uses-cert: stamp GOLD 4678-6D03-FB73-8A4D
    void observeAt(core::Delay<core::ms> now)
    {
        window_.observe(boot::sampleOf(analog_), at(now));
    }

    /// Seconds matured at the instant.
    // uses-cert: stamp GOLD D689-A84E-30DF-BE99
    [[nodiscard]] core::Delay<core::s> maturedAt(
        core::Delay<core::ms> now) const
    {
        return window_.matured(at(now));
    }

    fakes::FakeAnalogView analog_;
    boot::AnalogOnWindow window_;
};

}  // namespace

// uses-cert: stamp GOLD 6AAB-3F5C-D161-C279
TEST_F(AnalogOnWindowTest, NothingMaturesBeforeAnyReading)
{
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs), core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD 30EC-B1BE-FC47-A2C1
TEST_F(AnalogOnWindowTest, TheSampleCarriesTheStateAndThePowerOns)
{
    analog_.powerOn();
    const boot::AnalogSample sample = boot::sampleOf(analog_);
    EXPECT_EQ(sample.state, boot::AnalogState::On);
    EXPECT_EQ(sample.powerEpoch, core::PowerEpoch::first().next());
}

// uses-cert: stamp GOLD D246-C5A7-F3FE-D425
TEST_F(AnalogOnWindowTest, WholeSecondsAreCountedWhileOn)
{
    analog_.powerOn();
    observeAt(kStart);
    EXPECT_EQ(maturedAt(boot_test::kJustUnderOneHourMs),
              boot_test::kOneHour - core::Delay<core::s>{1});
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs), boot_test::kOneHour);
}

// uses-cert: stamp GOLD 107E-55A9-A19B-CE37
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
// uses-cert: stamp GOLD 7456-3884-61BE-3919
TEST_F(AnalogOnWindowTest, AnUnseenPowerCycleStartsTheCountAgain)
{
    analog_.powerOn();
    observeAt(kStart);
    analog_.powerOff();
    analog_.powerOn();
    observeAt(boot_test::kOneHourMs);
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs), core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD AF25-4B84-610E-FA60
TEST_F(AnalogOnWindowTest, AnInstantBeforeTheStartMaturesNothing)
{
    analog_.powerOn();
    observeAt(boot_test::kOneHourMs);
    EXPECT_EQ(maturedAt(kStart), core::Delay<core::s>{0});
}

/// A restart drops the count; the next reading starts it again.
// uses-cert: stamp GOLD 41CA-CE69-45E8-E5E3
TEST_F(AnalogOnWindowTest, ARestartDropsTheCount)
{
    analog_.powerOn();
    observeAt(kStart);
    window_.restart();
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs).value(), 0);
    observeAt(boot_test::kOneHourMs);
    EXPECT_EQ(maturedAt(boot_test::kOneHourMs).value(), 0);
}
