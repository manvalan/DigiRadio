// uses-cert: stamp-file GOLD 2CFF-E821-CE58-1BE4
/// @file
/// Host tests of the health of a radio built after its readers.

#include <gtest/gtest.h>

#include "fake_radio_health_source.hpp"
#include "radio_health/radio_health_bridge.hpp"

/// Before the radio exists the card says the analog side is off.
// uses-cert: stamp GOLD AC62-60BB-4119-CEB4
TEST(RadioHealthBridge, AnswersAnIdleRadioUntilBound)
{
    const radio_health::RadioHealthBridge bridge;
    const radio::RadioHealth health = bridge.health();
    EXPECT_EQ(health.analog, radio::AnalogSupply::Off);
    EXPECT_EQ(health.chip.run, radio::ChipRun::NotBooted);
}

/// Once bound it answers what the radio publishes.
// uses-cert: stamp GOLD 124D-2332-95EA-2DB8
TEST(RadioHealthBridge, ReadsTheBoundSource)
{
    radio_test::FakeRadioHealthSource source;
    source.value.analog = radio::AnalogSupply::On;
    radio_health::RadioHealthBridge bridge;
    bridge.bind(source);
    EXPECT_EQ(bridge.health().analog, radio::AnalogSupply::On);
}
