// uses-cert: stamp-file GOLD 42AE-5AF0-A1CE-ADE5
/// @file
/// Host tests of the port of POWER_UP and of the injection over the trial
/// objects of the radio: adopt, the fallback, choose and clear.

#include <gtest/gtest.h>

#include <array>
#include <optional>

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

/// Each value of a trial alone, with a byte apart from the factory one.
const std::array<api::TrialPowerUpValues, tc::kValueCount> kEachValue{{
    {.ibias = tc::kBias},
    {.ibiasRun = tc::kRunBias},
    {.ctun = tc::kTrim},
    {.trSize = tc::kTrSize},
    {.arg9 = tc::kArg9},
}};

/// The values of the trial put over the ones of the base.
// uses-cert: stamp GOLD 3A62-0C7C-DC1F-B30B
api::TrialPowerUpValues over(const api::TrialPowerUpValues& base,
                             const api::TrialPowerUpValues& trial)
{
    return {trial.ibias.or_else([&] { return base.ibias; }),
            trial.ibiasRun.or_else([&] { return base.ibiasRun; }),
            trial.ctun.or_else([&] { return base.ctun; }),
            trial.trSize.or_else([&] { return base.trSize; }),
            trial.arg9.or_else([&] { return base.arg9; })};
}

/// Expects the five values seen to be the ones expected.
// uses-cert: stamp GOLD 5AB5-55E2-E1AC-DD88
void expectSameValues(const api::TrialPowerUpValues& seen,
                      const api::TrialPowerUpValues& expected)
{
    EXPECT_EQ(seen.ibias, expected.ibias);
    EXPECT_EQ(seen.ibiasRun, expected.ibiasRun);
    EXPECT_EQ(seen.ctun, expected.ctun);
    EXPECT_EQ(seen.trSize, expected.trSize);
    EXPECT_EQ(seen.arg9, expected.arg9);
}

/// Adopting one value changes that value alone, pending and at next boot.
// uses-cert: stamp GOLD 484C-E247-9B88-BCBB
void expectOnlyItChanges(const api::TrialPowerUpValues& one)
{
    BootAdapterRig rig;
    const api::TrialPowerUpValues factory = rig.adapter.powerUp().factory;
    ASSERT_TRUE(rig.adapter.adopt(one));
    const api::TrialPowerUpView view = rig.adapter.powerUp();
    expectSameValues(view.pending, one);
    expectSameValues(view.next, over(factory, one));
}

}  // namespace

/// Each value adopted alone lands in its own place and in no other.
// uses-cert: stamp GOLD 59ED-F79E-9EE6-6336
TEST(TrialBootAdapter, EachValueLandsInItsOwnPlace)
{
    for (const api::TrialPowerUpValues& one : kEachValue) {
        SCOPED_TRACE(testing::PrintToString(one.ibias) +
                     testing::PrintToString(one.ibiasRun));
        expectOnlyItChanges(one);
    }
}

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
