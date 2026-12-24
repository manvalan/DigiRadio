// uses-cert: stamp-file GOLD 6284-A43B-07E9-CB1E
/// @file
/// Host tests of the radio health value and of its source seam.

#include <gtest/gtest.h>

#include "fake_radio_health_source.hpp"
#include "radio/radio_health.hpp"

namespace {

// uses-cert: stamp GOLD E500-59C0-3E9D-631E
TEST(RadioHealth, startsWithTheAnalogSideOff)
{
    const radio::RadioHealth health{};
    EXPECT_EQ(health.analog, radio::AnalogSupply::Off);
    EXPECT_EQ(health.chip.band, std::nullopt);
    EXPECT_EQ(health.chip.run, radio::ChipRun::NotBooted);
    EXPECT_FALSE(health.lastError.has_value());
    EXPECT_FALSE(health.fm.has_value());
    EXPECT_FALSE(health.dab.has_value());
}

// uses-cert: stamp GOLD 2EA4-CF44-363D-17C0
TEST(RadioHealthSource, givesTheHealthItHolds)
{
    radio_test::FakeRadioHealthSource fake;
    fake.value.analog = radio::AnalogSupply::On;
    const radio::IRadioHealthSource& source = fake;
    EXPECT_EQ(source.health().analog, radio::AnalogSupply::On);
}

}  // namespace
