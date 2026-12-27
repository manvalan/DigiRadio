// uses-cert: stamp-file GOLD 24E3-9355-60F1-E06E
/// @file
/// Host tests of the port of POWER_UP and of the injection over the trial
/// objects of the radio: adopt, the fallback, choose and clear.

#include <gtest/gtest.h>

#include "crystal_values.hpp"
#include "radio_api/trial_boot_adapter.hpp"
#include "trial_boot_adapter_test_constants.hpp"

namespace {

namespace tc = trial_boot_adapter_test;

/// The adapter over a trial of fixed factory values.
// uses-cert: stamp GOLD DDA5-F55C-CC2C-9B2B
struct BootAdapterRig {
    /// The factory values.
    radio_test::FixedPowerUp factory;
    /// The trial of POWER_UP.
    radio::TrialPowerUp trial{factory};
    /// The injection.
    radio::TrialInjection injection;
    /// The unit under test.
    radio_api::TrialBootAdapter adapter{{trial, injection}};
};

/// Values with IBIAS_RUN only.
// uses-cert: stamp GOLD FF66-037A-B37A-FDDE
api::TrialPowerUpValues runBiasOnly(std::uint8_t runBias)
{
    api::TrialPowerUpValues values;
    values.ibiasRun = runBias;
    return values;
}

}  // namespace

/// Adopted values reach the next boot and add to the pending ones.
// uses-cert: stamp GOLD 4080-1086-85C3-A4DC
TEST(TrialBootAdapter, AdoptAddsToThePending)
{
    BootAdapterRig rig;
    ASSERT_TRUE(rig.adapter.adopt(runBiasOnly(tc::kRunBias)));
    api::TrialPowerUpValues trim;
    trim.ctun = tc::kTrim;
    ASSERT_TRUE(rig.adapter.adopt(trim));
    const radio::PowerUpParams next = rig.trial.powerUp();
    EXPECT_EQ(next.extras.runBias.value(), tc::kRunBias);
    EXPECT_EQ(next.trim.value(), tc::kTrim);
    const api::TrialPowerUpView view = rig.adapter.powerUp();
    EXPECT_EQ(view.pending.ibiasRun, tc::kRunBias);
    EXPECT_EQ(view.next.ctun, tc::kTrim);
    EXPECT_EQ(view.factory.ctun, rig.factory.params.trim.value());
    EXPECT_FALSE(view.pending.ibias.has_value());
}

/// A value out of the range of the chip changes nothing.
// uses-cert: stamp GOLD 55F0-AE62-7E0C-0BA0
TEST(TrialBootAdapter, OutOfRangeChangesNothing)
{
    BootAdapterRig rig;
    api::TrialPowerUpValues values = runBiasOnly(tc::kRunBias);
    values.trSize = tc::kTrSizePastMax;
    EXPECT_EQ(rig.adapter.adopt(values).error(),
              api::TrialPowerUpRefusal::OutOfRange);
    EXPECT_EQ(rig.trial.powerUp(), rig.factory.params);
}

/// A failed boot shows the values dropped and its error.
// uses-cert: stamp GOLD 3186-4519-A0D8-9078
TEST(TrialBootAdapter, ShowsTheFallback)
{
    BootAdapterRig rig;
    ASSERT_TRUE(rig.adapter.adopt(runBiasOnly(tc::kRunBias)));
    ASSERT_TRUE(rig.trial.fallBack(radio::RadioError::Timeout));
    const api::TrialPowerUpView view = rig.adapter.powerUp();
    ASSERT_TRUE(view.fallback.has_value());
    EXPECT_EQ(view.fallback->discarded.ibiasRun, tc::kRunBias);
    EXPECT_EQ(view.fallback->error, tc::kTimeoutName);
    EXPECT_FALSE(view.pending.ibiasRun.has_value());
}

/// The injection chosen is the one of the next tunes.
// uses-cert: stamp GOLD 2E69-A3EF-3AFF-4140
TEST(TrialBootAdapter, ChoosesTheInjection)
{
    BootAdapterRig rig;
    rig.adapter.choose(api::TrialInjectionMode::High);
    EXPECT_EQ(rig.injection.injection(), radio::TuneInjection::High);
    EXPECT_EQ(rig.adapter.injection(), api::TrialInjectionMode::High);
    rig.adapter.choose(api::TrialInjectionMode::Low);
    EXPECT_EQ(rig.injection.injection(), radio::TuneInjection::Low);
}

/// clear() brings back the factory POWER_UP, no fallback and Automatic.
// uses-cert: stamp GOLD 8435-2FEE-5FD7-62D2
TEST(TrialBootAdapter, ClearBringsTheFactoryBack)
{
    BootAdapterRig rig;
    ASSERT_TRUE(rig.adapter.adopt(runBiasOnly(tc::kRunBias)));
    ASSERT_TRUE(rig.trial.fallBack(radio::RadioError::Timeout));
    ASSERT_TRUE(rig.adapter.adopt(runBiasOnly(tc::kRunBias)));
    rig.adapter.choose(api::TrialInjectionMode::High);
    rig.adapter.clear();
    EXPECT_EQ(rig.trial.powerUp(), rig.factory.params);
    EXPECT_FALSE(rig.adapter.powerUp().fallback.has_value());
    EXPECT_EQ(rig.injection.injection(), radio::TuneInjection::Automatic);
}
