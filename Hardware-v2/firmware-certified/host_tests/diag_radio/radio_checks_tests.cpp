// uses-cert: stamp-file GOLD D654-9C81-9FE3-D49B
/// @file
/// Host tests of the checks of the radio and of its image store.

#include <thread>

#include <gtest/gtest.h>

#include "diag_fakes.hpp"
#include "diag_radio/radio_checks.hpp"
#include "radio/health_box.hpp"
#include "radio_checks_test_constants.hpp"

namespace {

using diag::Outcome;
using radio_checks_test::kLaterMs;
using radio_checks_test::kNowMs;

/// A health the test writes.
// uses-cert: stamp GOLD A027-6B05-D093-532A
class FakeHealth final : public radio::IRadioHealthSource {
public:
    // uses-cert: stamp GOLD 566A-DDFD-47D7-F205
    [[nodiscard]] radio::RadioHealth health() const override
    {
        return value;
    }

    /// What the next read returns.
    radio::RadioHealth value{};
};

/// A powered chip that runs the application of the band.
// uses-cert: stamp GOLD E55C-2FAC-5BD3-6FF5
radio::RadioHealth bootedOn(radio::Band band)
{
    radio::RadioHealth health;
    health.analog = radio::AnalogSupply::On;
    health.chip.band = band;
    health.chip.run = radio::ChipRun::Booted;
    return health;
}

/// A valid store with every image good.
// uses-cert: stamp GOLD 25CD-F8BD-224A-26C9
radio::StoreReport goodStore()
{
    radio::StoreReport store;
    store.state = radio::StoreState::Valid;
    for (auto& image : store.images) {
        image.verdict = radio::ImageVerdict::Good;
    }
    return store;
}

/// Outcome and detail together.
// uses-cert: stamp GOLD E739-8F20-F48B-202E
void expectReading(const diag::Reading& reading, Outcome outcome,
                   std::string_view detail)
{
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view(reading.detail.data()), detail);
}

/// The checks over a fake health, bound, and a fake clock.
// uses-cert: stamp GOLD 705D-8461-4773-5E05
class RadioChecksTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 2B3C-B1B9-34B3-3CF8
    void SetUp() override
    {
        clock.uptime = kNowMs;
        checks.health.bind(source);
    }

    FakeHealth source;
    diag_test::FakeClock clock;
    diag::RadioChecks checks{clock};
};

// uses-cert: stamp GOLD 4DA6-CB9F-BD15-177B
TEST(RadioChecksUnbound, AnswerNotRunNotBuilt)
{
    const diag_test::FakeClock clock;
    const diag::RadioChecks checks{clock};
    expectReading(checks.radio.read(), Outcome::NotRun, "radio_not_built");
    expectReading(checks.store.read(), Outcome::NotRun, "radio_not_built");
    EXPECT_FALSE(checks.radio.read().takenAtMs.has_value());
}

// uses-cert: stamp GOLD 5F2C-270D-55A2-558A
TEST_F(RadioChecksTest, AnalogOffIsNotRunEvenWhenBootedOrFailing)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.analog = radio::AnalogSupply::Off;
    expectReading(checks.radio.read(), Outcome::NotRun, "analog_off");
    source.value.lastError = radio::RadioError::Bus;
    expectReading(checks.radio.read(), Outcome::NotRun, "analog_off");
}

// uses-cert: stamp GOLD DE46-BEAE-41E0-EBA9
TEST_F(RadioChecksTest, BootedFmPassesStampedAtTheRead)
{
    source.value = bootedOn(radio::Band::Fm);
    expectReading(checks.radio.read(), Outcome::Passed, "fm_booted");
    EXPECT_EQ(checks.radio.read().takenAtMs, kNowMs);
    clock.uptime = kLaterMs;
    EXPECT_EQ(checks.radio.read().takenAtMs, kLaterMs);
}

// uses-cert: stamp GOLD B85A-DD34-F60A-D233
TEST_F(RadioChecksTest, BootedDabPasses)
{
    source.value = bootedOn(radio::Band::Dab);
    expectReading(checks.radio.read(), Outcome::Passed, "dab_booted");
}

// uses-cert: stamp GOLD 3CA1-5623-0C9C-5A0F
TEST_F(RadioChecksTest, ErrorFailsWithItsName)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.lastError = radio::RadioError::ChipMute;
    expectReading(checks.radio.read(), Outcome::Failed, "chip_mute");
}

// uses-cert: stamp GOLD 1DB0-106D-47A2-76B0
TEST_F(RadioChecksTest, PoweredButNotBootedFails)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.chip.run = radio::ChipRun::NotBooted;
    expectReading(checks.radio.read(), Outcome::Failed, "not_booted");
}

// uses-cert: stamp GOLD 4197-1B1C-8F61-7359
TEST_F(RadioChecksTest, NeverAskedForABandIsNotRun)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.chip.run = radio::ChipRun::NotBooted;
    source.value.chip.band.reset();
    expectReading(checks.radio.read(), Outcome::NotRun, "not_requested");
}

// uses-cert: stamp GOLD 8936-04F7-1F39-BAB0
TEST_F(RadioChecksTest, BootedWithoutBandFails)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.chip.band.reset();
    expectReading(checks.radio.read(), Outcome::Failed, "not_booted");
}

// uses-cert: stamp GOLD DAB9-DC62-E673-4110
TEST_F(RadioChecksTest, StoreNotInspectedIsNotRun)
{
    expectReading(checks.store.read(), Outcome::NotRun, "not_inspected");
}

// uses-cert: stamp GOLD 7851-F885-C036-AAFB
TEST_F(RadioChecksTest, AbsentStoreFails)
{
    source.value.store = radio::StoreReport{};
    expectReading(checks.store.read(), Outcome::Failed, "absent");
}

// uses-cert: stamp GOLD 967C-2676-4B15-B69D
TEST_F(RadioChecksTest, BadCrcStoreFails)
{
    source.value.store = goodStore();
    source.value.store->state = radio::StoreState::CrcBad;
    expectReading(checks.store.read(), Outcome::Failed, "crc_bad");
}

// uses-cert: stamp GOLD 943D-116C-39CB-7E61
TEST_F(RadioChecksTest, ValidStateWithABadImageFails)
{
    source.value.store = goodStore();
    source.value.store->images.back().verdict = radio::ImageVerdict::Bad;
    expectReading(checks.store.read(), Outcome::Failed, "crc_bad");
}

// uses-cert: stamp GOLD 11D3-28BE-72CE-3EB9
TEST_F(RadioChecksTest, ValidStorePassesWithTheAnalogSideOff)
{
    source.value.store = goodStore();
    expectReading(checks.store.read(), Outcome::Passed, "valid");
    EXPECT_EQ(checks.store.read().takenAtMs, kNowMs);
}

// uses-cert: stamp GOLD 4C35-51DE-DCCA-9905
TEST_F(RadioChecksTest, ReadOnlyQueriesTheSource)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.store = goodStore();
    const auto first = checks.radio.read();
    static_cast<void>(checks.store.read());
    const auto second = checks.radio.read();
    EXPECT_EQ(first.outcome, second.outcome);
    EXPECT_EQ(first.detail, second.detail);
    EXPECT_EQ(source.value.chip.run, radio::ChipRun::Booted);
    EXPECT_FALSE(source.value.lastError.has_value());
    EXPECT_EQ(source.value.analog, radio::AnalogSupply::On);
}

/// Publishes a booted chip again and again, as the radio task does.
// uses-cert: stamp GOLD 4E9B-54CC-D017-0E02
void publishRounds(radio::HealthBox& box)
{
    for (int i = 0; i < radio_checks_test::kRounds; ++i) {
        box.publish(bootedOn(radio::Band::Fm));
    }
}

// uses-cert: stamp GOLD ACC3-58B2-6561-BFDB
TEST(RadioChecksThreads, ReadWhileTheOwnerBindsAndPublishes)
{
    radio::HealthBox box{goodStore()};
    const diag_test::FakeClock clock;
    diag::RadioChecks checks{clock};
    std::thread owner([&checks, &box] {
        checks.health.bind(box);
        publishRounds(box);
    });
    for (int i = 0; i < radio_checks_test::kRounds; ++i) {
        static_cast<void>(checks.radio.read());
        static_cast<void>(checks.store.read());
    }
    owner.join();
    expectReading(checks.radio.read(), Outcome::Passed, "fm_booted");
}

}  // namespace
