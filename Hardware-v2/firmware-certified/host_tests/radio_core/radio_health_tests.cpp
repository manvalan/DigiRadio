// uses-cert: stamp-file GOLD FCF6-5D2E-3414-153B
/// @file
/// Host tests of the radio health value and of its source seam.

#include <gtest/gtest.h>

#include "fake_radio_health_source.hpp"
#include "radio/radio_health.hpp"

namespace {

// uses-cert: stamp GOLD 5B01-12A2-8488-CBF4
TEST(RadioHealth, startsWithTheAnalogSideOff)
{
    const radio::RadioHealth health{};
    EXPECT_FALSE(health.analog);
    EXPECT_EQ(health.chip.band, radio::RadioBand::None);
    EXPECT_FALSE(health.chip.booted);
    EXPECT_FALSE(health.lastError.has_value());
    EXPECT_FALSE(health.fm.has_value());
    EXPECT_FALSE(health.dab.has_value());
}

// uses-cert: stamp GOLD 5DF9-CE38-56B8-A4D9
TEST(RadioHealthSource, givesTheHealthItHolds)
{
    radio_test::FakeRadioHealthSource fake;
    fake.value.analog = true;
    const radio::IRadioHealthSource& source = fake;
    EXPECT_TRUE(source.health().analog);
}

}  // namespace
