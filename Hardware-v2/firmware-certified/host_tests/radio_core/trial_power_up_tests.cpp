// uses-cert: stamp-file GOLD 73D5-51E0-C708-F738
/// @file
/// Host tests of the POWER_UP trial: values in RAM, applied at the next
/// boot, and one fallback to the factory values.

#include <algorithm>

#include <gtest/gtest.h>

#include "boot_fakes.hpp"
#include "crystal_command_values.hpp"
#include "crystal_values.hpp"
#include "full_power_up_trial.hpp"
#include "radio/boot_loader.hpp"
#include "radio/post_boot_configurator.hpp"
#include "radio/trial_power_up.hpp"
#include "radio_test_constants.hpp"

namespace {

/// A loader whose POWER_UP comes from a trial over fixed values.
// uses-cert: stamp GOLD B1A0-0D97-3A67-7098
struct TrialRig {
    /// Clock, journal and chip.
    radio_test::Bench bench;
    /// Lines and transport.
    radio_test::Wires wires{bench};
    /// Synthetic images.
    radio_test::Images images;
    /// Configuration after BOOT.
    radio::PostBootConfigurator setup{wires.transport};
    /// The factory values.
    radio_test::FixedPowerUp factory;
    /// The unit under test.
    radio::TrialPowerUp trial{factory};
    /// The loader asks the trial for the values and for the fallback.
    radio::BootLoader loader{
        {wires.transport, wires.pin, wires.delay, bench.time, setup, &trial},
        {images.patch, images.fm, images.dab},
        trial};
};

/// A trial of IBIAS_RUN only.
// uses-cert: stamp GOLD A0A8-3196-6439-4F08
radio::PowerUpTrial runBiasTrial()
{
    radio::PowerUpTrial trial;
    trial.runBias = radio::CrystalRunBias::fixed(radio_test::kTrialRunBias);
    return trial;
}

/// Times POWER_UP was sent.
// uses-cert: stamp GOLD B05F-8F4D-9E22-552E
std::ptrdiff_t powerUps(const radio_test::Bench& bench)
{
    return std::ranges::count(
        bench.journal,
        radio_test::Event{radio_test::Step::Command,
                          radio_test::kSeenPowerUp});
}

/// IBIAS_RUN of the last POWER_UP.
// uses-cert: stamp GOLD 13D9-410C-2659-D176
std::uint8_t lastRunBias(const radio_test::Bench& bench)
{
    return bench.chip.powerUpSent().at(radio_test::kPowerUpRunBiasAt);
}

}  // namespace

/// Without a trial the source gives the factory values.
// uses-cert: stamp GOLD 679E-0470-8892-3D0A
TEST(TrialPowerUp, EmptyTrialIsTheFactory)
{
    TrialRig rig;
    EXPECT_EQ(rig.trial.powerUp(), radio_test::kBootParams);
    EXPECT_TRUE(rig.trial.state().pending.empty());
    EXPECT_FALSE(rig.trial.state().fallback.has_value());
}

/// A trial changes only its own values; clear() brings the factory back.
// uses-cert: stamp GOLD 9524-B321-4E53-E4EA
TEST(TrialPowerUp, AdoptThenClear)
{
    TrialRig rig;
    rig.trial.adopt(runBiasTrial());
    EXPECT_EQ(rig.trial.powerUp().extras.runBias.value(),
              radio_test::kTrialRunBias);
    EXPECT_EQ(rig.trial.powerUp().bias, radio_test::kBootParams.bias);
    EXPECT_EQ(rig.trial.factory(), radio_test::kBootParams);
    rig.trial.clear();
    EXPECT_EQ(rig.trial.powerUp(), radio_test::kBootParams);
}

/// The next boot sends the trial value.
// uses-cert: stamp GOLD 1F27-A944-0872-B155
TEST(TrialPowerUp, NextBootSendsTheTrial)
{
    TrialRig rig;
    rig.trial.adopt(runBiasTrial());
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(lastRunBias(rig.bench), radio_test::kTrialRunBias);
    EXPECT_EQ(powerUps(rig.bench), 1);
}

/// A boot that fails with the trial runs once more with the factory.
// uses-cert: stamp GOLD 662E-3719-1C61-788E
TEST(TrialPowerUp, FailedTrialBootFallsBackOnce)
{
    TrialRig rig;
    rig.bench.chip.script().stallingRunBias = radio_test::kTrialRunBias;
    rig.trial.adopt(runBiasTrial());
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(powerUps(rig.bench), 2);
    EXPECT_EQ(lastRunBias(rig.bench), radio_test::kFactoryRunBias);
    const radio::PowerUpTrialState state = rig.trial.state();
    ASSERT_TRUE(state.fallback.has_value());
    EXPECT_EQ(state.fallback->discarded, runBiasTrial());
    EXPECT_EQ(state.fallback->error, radio::RadioError::CommandRejected);
    EXPECT_TRUE(state.pending.empty());
}

/// When the factory values fail too, there is no third boot.
// uses-cert: stamp GOLD F6D1-E138-D453-1D8C
TEST(TrialPowerUp, FactoryFailureIsNotRetried)
{
    TrialRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenBoot;
    rig.trial.adopt(runBiasTrial());
    EXPECT_FALSE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(powerUps(rig.bench), 2);
    EXPECT_EQ(rig.loader.state().phase(), radio::BootPhase::Failed);
}

/// Without a trial a failed boot is not retried.
// uses-cert: stamp GOLD A351-ED98-4B34-F313
TEST(TrialPowerUp, NoTrialNoRetry)
{
    TrialRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenBoot;
    EXPECT_FALSE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(powerUps(rig.bench), 1);
    EXPECT_FALSE(rig.trial.state().fallback.has_value());
}

/// A new trial forgets the fallback of the one before.
// uses-cert: stamp GOLD 79FE-1DF3-DBA9-A7E2
TEST(TrialPowerUp, AdoptForgetsTheFallback)
{
    TrialRig rig;
    rig.trial.adopt(runBiasTrial());
    EXPECT_TRUE(rig.trial.fallBack(radio::RadioError::Timeout));
    EXPECT_FALSE(rig.trial.fallBack(radio::RadioError::Timeout));
    rig.trial.adopt(runBiasTrial());
    EXPECT_FALSE(rig.trial.state().fallback.has_value());
}

/// Every value of the trial, not IBIAS_RUN alone, reaches POWER_UP.
// uses-cert: stamp GOLD 646C-8A51-83B0-3F43
TEST(TrialPowerUp, EveryTrialValueReachesPowerUp)
{
    TrialRig rig;
    rig.trial.adopt(radio_test::fullPowerUpTrial());
    EXPECT_EQ(rig.trial.powerUp(), radio_test::kFullTrialParams);
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_TRUE(std::ranges::equal(rig.bench.chip.powerUpSent(),
                                   radio_test::kFullTrialPowerUpBytes));
}
