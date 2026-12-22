// uses-cert: stamp-file GOLD 9455-C305-A3F1-91BB
/// @file
/// Host tests of the health of a radio built after its readers.

#include <gtest/gtest.h>

#include "fake_radio_health_source.hpp"
#include "radio_health/radio_health_bridge.hpp"

/// Before the radio exists the card says the analog side is off.
// uses-cert: stamp GOLD EE94-34EC-3462-4C89
TEST(RadioHealthBridge, AnswersAnIdleRadioUntilBound)
{
    const radio_health::RadioHealthBridge bridge;
    const radio::RadioHealth health = bridge.health();
    EXPECT_FALSE(health.analog);
    EXPECT_FALSE(health.chip.booted);
}

/// Once bound it answers what the radio publishes.
// uses-cert: stamp GOLD 0D30-3DBD-D5B4-1B8C
TEST(RadioHealthBridge, ReadsTheBoundSource)
{
    radio_test::FakeRadioHealthSource source;
    source.value.analog = true;
    radio_health::RadioHealthBridge bridge;
    bridge.bind(source);
    EXPECT_TRUE(bridge.health().analog);
}
