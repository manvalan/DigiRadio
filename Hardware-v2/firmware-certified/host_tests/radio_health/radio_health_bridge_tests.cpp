// uses-cert: stamp-file GOLD 4BAF-1771-CB2F-6BCD
/// @file
/// Host tests of the health of a radio built after its readers.

#include <gtest/gtest.h>

#include "fake_radio_health_source.hpp"
#include "radio_health/radio_health_bridge.hpp"

/// Before the radio exists the card says the analog side is off.
// uses-cert: stamp GOLD 5A96-B133-7CF9-6BFC
TEST(RadioHealthBridge, AnswersAnIdleRadioUntilBound)
{
    const radio_health::RadioHealthBridge bridge;
    const radio::RadioHealth health = bridge.health();
    EXPECT_EQ(health.analog, radio::AnalogSupply::Off);
    EXPECT_EQ(health.chip.run, radio::ChipRun::NotBooted);
}

/// Once bound it answers what the radio publishes.
// uses-cert: stamp GOLD A3E1-6EE4-34D9-E203
TEST(RadioHealthBridge, ReadsTheBoundSource)
{
    radio_test::FakeRadioHealthSource source;
    source.value.analog = radio::AnalogSupply::On;
    radio_health::RadioHealthBridge bridge;
    bridge.bind(source);
    EXPECT_EQ(bridge.health().analog, radio::AnalogSupply::On);
}
