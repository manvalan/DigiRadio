// uses-cert: stamp-file GOLD B3EF-3981-5203-A9E4
/// @file
/// Host tests of the health of a radio built after its readers.

#include <gtest/gtest.h>

#include "fake_radio_health_source.hpp"
#include "radio_health/mirrored_health.hpp"
#include "radio_health/radio_health_bridge.hpp"

namespace {

/// A copy whose outcome the test sets.
// uses-cert: stamp GOLD 8147-5364-AB0D-E2EC
struct FakeMirrorReport final : public radio::IMirrorReport {
    /// What outcome() answers.
    radio::MirrorOutcome value{radio::MirrorOutcome::Pending};

    /// The outcome set last.
    // uses-cert: stamp GOLD 5E7C-E98B-1320-B42D
    [[nodiscard]] radio::MirrorOutcome outcome() const noexcept override
    {
        return value;
    }
};

}  // namespace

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

/// The images the radio publishes carry what the first copy did.
// uses-cert: stamp GOLD EDFD-D834-23B0-1A1A
TEST(MirroredHealth, AddsTheOutcomeOfTheCopyToTheImages)
{
    radio_test::FakeRadioHealthSource source;
    source.value.images = radio::ImagesReport{radio::SourceChoice::u3(), {}};
    FakeMirrorReport mirror;
    mirror.value = radio::MirrorOutcome::Copied;
    radio_health::MirroredHealth health{mirror};
    health.bind(source);
    ASSERT_TRUE(health.health().images.has_value());
    EXPECT_EQ(health.health().images->mirror, radio::MirrorOutcome::Copied);
}

/// Before the bind, and while the radio names no images, nothing is added.
// uses-cert: stamp GOLD F5C1-F733-2965-35C8
TEST(MirroredHealth, AddsNothingWithoutImages)
{
    radio_test::FakeRadioHealthSource source;
    const FakeMirrorReport mirror;
    radio_health::MirroredHealth health{mirror};
    EXPECT_FALSE(health.health().images.has_value());
    health.bind(source);
    EXPECT_FALSE(health.health().images.has_value());
}
