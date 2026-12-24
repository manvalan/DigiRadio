// uses-cert: stamp-file GOLD 4704-4DE9-B6D9-5256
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
// uses-cert: stamp GOLD C6FA-4100-0D86-CAD4
class FakeHealth final : public radio::IRadioHealthSource {
public:
    // uses-cert: stamp GOLD 745C-A688-EE56-C2AD
    [[nodiscard]] radio::RadioHealth health() const override
    {
        return value;
    }

    /// What the next read returns.
    radio::RadioHealth value{};
};

/// A powered chip that runs the application of the band.
// uses-cert: stamp GOLD E25C-1F4B-F0F4-2C80
radio::RadioHealth bootedOn(radio::Band band)
{
    radio::RadioHealth health;
    health.analog = radio::AnalogSupply::On;
    health.chip.band = band;
    health.chip.run = radio::ChipRun::Booted;
    return health;
}

/// A valid store with every image good.
// uses-cert: stamp GOLD E917-F21D-FD88-3FC9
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
// uses-cert: stamp GOLD D17E-A2C5-9FF3-EFE4
void expectReading(const diag::Reading& reading, Outcome outcome,
                   std::string_view detail)
{
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view(reading.detail.data()), detail);
}

/// The checks over a fake health, bound, and a fake clock.
// uses-cert: stamp GOLD B019-B70C-E4BE-AE80
class RadioChecksTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 514C-CAAB-3F6A-56A2
    void SetUp() override
    {
        clock.uptime = kNowMs;
        checks.health.bind(source);
    }

    FakeHealth source;
    diag_test::FakeClock clock;
    diag::RadioChecks checks{clock};
};

// uses-cert: stamp GOLD 6A03-40C9-1E04-51C8
TEST(RadioChecksUnbound, AnswerNotRunNotBuilt)
{
    const diag_test::FakeClock clock;
    const diag::RadioChecks checks{clock};
    expectReading(checks.radio.read(), Outcome::NotRun, "radio_not_built");
    expectReading(checks.store.read(), Outcome::NotRun, "radio_not_built");
    EXPECT_FALSE(checks.radio.read().takenAtMs.has_value());
}

// uses-cert: stamp GOLD 4CEC-602F-29A0-AAE7
TEST_F(RadioChecksTest, AnalogOffIsNotRunEvenWhenBootedOrFailing)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.analog = radio::AnalogSupply::Off;
    expectReading(checks.radio.read(), Outcome::NotRun, "analog_off");
    source.value.lastError = radio::RadioError::Bus;
    expectReading(checks.radio.read(), Outcome::NotRun, "analog_off");
}

// uses-cert: stamp GOLD BB6C-CC93-0E52-0650
TEST_F(RadioChecksTest, BootedFmPassesStampedAtTheRead)
{
    source.value = bootedOn(radio::Band::Fm);
    expectReading(checks.radio.read(), Outcome::Passed, "fm_booted");
    EXPECT_EQ(checks.radio.read().takenAtMs, kNowMs);
    clock.uptime = kLaterMs;
    EXPECT_EQ(checks.radio.read().takenAtMs, kLaterMs);
}

// uses-cert: stamp GOLD 0563-797F-C678-52E0
TEST_F(RadioChecksTest, BootedDabPasses)
{
    source.value = bootedOn(radio::Band::Dab);
    expectReading(checks.radio.read(), Outcome::Passed, "dab_booted");
}

// uses-cert: stamp GOLD 9A97-D6AF-6305-35ED
TEST_F(RadioChecksTest, ErrorFailsWithItsName)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.lastError = radio::RadioError::ChipMute;
    expectReading(checks.radio.read(), Outcome::Failed, "chip_mute");
}

// uses-cert: stamp GOLD 22A9-8795-D7B1-9DB6
TEST_F(RadioChecksTest, PoweredButNotBootedFails)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.chip.run = radio::ChipRun::NotBooted;
    expectReading(checks.radio.read(), Outcome::Failed, "not_booted");
}

// uses-cert: stamp GOLD 1DBE-CFBD-8FA5-AD0E
TEST_F(RadioChecksTest, NeverAskedForABandIsNotRun)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.chip.run = radio::ChipRun::NotBooted;
    source.value.chip.band.reset();
    expectReading(checks.radio.read(), Outcome::NotRun, "not_requested");
}

// uses-cert: stamp GOLD A396-956A-82FB-C3B9
TEST_F(RadioChecksTest, BootedWithoutBandFails)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.chip.band.reset();
    expectReading(checks.radio.read(), Outcome::Failed, "not_booted");
}

// uses-cert: stamp GOLD 5D30-378C-E20D-0C71
TEST_F(RadioChecksTest, StoreNotInspectedIsNotRun)
{
    expectReading(checks.store.read(), Outcome::NotRun, "not_inspected");
}

// uses-cert: stamp GOLD 51A1-66DF-FF87-44A7
TEST_F(RadioChecksTest, AbsentStoreFails)
{
    source.value.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority)};
    expectReading(checks.store.read(), Outcome::Failed, "absent");
}

// uses-cert: stamp GOLD A62F-1D61-B58A-BF07
TEST_F(RadioChecksTest, BadCrcStoreFails)
{
    source.value.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority), goodStore()};
    source.value.images->store.state = radio::StoreState::CrcBad;
    expectReading(checks.store.read(), Outcome::Failed, "crc_bad");
}

// uses-cert: stamp GOLD 3E98-22E9-56CF-241A
TEST_F(RadioChecksTest, ValidStateWithABadImageFails)
{
    source.value.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority), goodStore()};
    source.value.images->store.images.back().verdict = radio::ImageVerdict::Bad;
    expectReading(checks.store.read(), Outcome::Failed, "crc_bad");
}

// uses-cert: stamp GOLD D8B5-0092-60EE-789E
TEST_F(RadioChecksTest, ValidStorePassesWithTheAnalogSideOff)
{
    source.value.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority), goodStore()};
    expectReading(checks.store.read(), Outcome::Passed, "valid");
    EXPECT_EQ(checks.store.read().takenAtMs, kNowMs);
}

// uses-cert: stamp GOLD B193-8ACB-EAD6-D735
TEST_F(RadioChecksTest, ReadOnlyQueriesTheSource)
{
    source.value = bootedOn(radio::Band::Fm);
    source.value.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority), goodStore()};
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
// uses-cert: stamp GOLD ED68-8676-5595-90DF
void publishRounds(radio::HealthBox& box)
{
    for (int i = 0; i < radio_checks_test::kRounds; ++i) {
        box.publish(bootedOn(radio::Band::Fm));
    }
}

// uses-cert: stamp GOLD 24E5-9367-EE7A-BA16
TEST(RadioChecksThreads, ReadWhileTheOwnerBindsAndPublishes)
{
    radio::HealthBox box{{radio::SourceChoice::internal(
                              radio::FallbackReason::Priority),
                          goodStore()}};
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
