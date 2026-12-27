// uses-cert: stamp-file GOLD DEC5-E596-35D3-9BE3
/// @file
/// Host tests of the apply command.

#include <gtest/gtest.h>

#include <algorithm>

#include "calibration_rig.hpp"
#include "service_test_constants.hpp"

namespace {

using radio_test::apply;
using radio_test::applyBias;
using radio_test::CalibrationRig;
using radio_test::errorOf;
using radio_test::reportOf;

/// The chip refuses POWER_UP with the applied bias only.
// uses-cert: stamp GOLD 51E6-A557-6DD4-5E71
void refuseTheNewBias(CalibrationRig& rig)
{
    rig.chip.duringTransfer([&rig] {
        const auto& sent = rig.bench.chip.powerUpSent();
        auto& refused = rig.bench.chip.script().refused;
        refused.reset();
        if (!sent.empty() && sent[radio_test::kPowerUpBiasAt] ==
                                 radio_test::kAppliedBias) {
            refused = radio_test::kSeenPowerUp;
        }
    });
}

/// FM tunes sent to the chip so far.
// uses-cert: stamp GOLD A2F5-B61B-6420-1B34
std::ptrdiff_t fmTunes(const CalibrationRig& rig)
{
    return std::ranges::count(rig.opcodes(),
                              std::uint32_t{radio_test::kSeenFmTune});
}

}  // namespace

// uses-cert: stamp GOLD ACD9-06DB-8BF3-1B1F
TEST(CrystalApplication, BootsWithTheValuesAndStoresThem)
{
    CalibrationRig rig;
    const auto status =
        rig.run(apply({radio_test::kRecordParams.bias,
                       radio_test::kRecordParams.crystal,
                       radio_test::kRecordParams.trim}));
    EXPECT_EQ(reportOf(status).persisted, radio::PersistOutcome::Persisted);
    EXPECT_EQ(rig.seams.store.saved, radio_test::kRecordParams);
    ASSERT_TRUE(status.health.crystal.has_value());
    EXPECT_EQ(status.health.crystal->origin, radio::CrystalOrigin::Nvs);
    EXPECT_EQ(rig.bench.chip.powerUpSent()[radio_test::kPowerUpBiasAt],
              radio_test::kRecordBias);
}

// uses-cert: stamp GOLD F883-0A39-2E12-33AC
TEST(CrystalApplication, KeepsTheValuesLeftOut)
{
    CalibrationRig rig;
    const auto applied = reportOf(rig.run(applyBias())).applied;
    EXPECT_EQ(applied.bias.value(), radio_test::kAppliedBias);
    EXPECT_EQ(applied.crystal, radio_test::kBootParams.crystal);
    EXPECT_EQ(applied.trim, radio_test::kBootParams.trim);
}

// uses-cert: stamp GOLD A993-77CE-8BC1-0AF5
TEST(CrystalApplication, GoesBackWhenTheChipDoesNotBoot)
{
    CalibrationRig rig;
    refuseTheNewBias(rig);
    const auto status = rig.run(applyBias());
    EXPECT_EQ(errorOf(status), radio::XtalError::BootFailed);
    EXPECT_FALSE(rig.seams.store.saved.has_value());
    EXPECT_EQ(rig.seams.crystal.powerUp(), radio_test::kBootParams);
    EXPECT_EQ(rig.seams.crystal.current().origin,
              radio::CrystalOrigin::Default);
}

// uses-cert: stamp GOLD 0ED9-E8FD-ADF2-F109
TEST(CrystalApplication, TellsWhenTheValuesAreNotStored)
{
    CalibrationRig rig;
    rig.seams.store.saveError = radio::XtalError::SaveFailed;
    const auto status = rig.run(applyBias());
    EXPECT_EQ(reportOf(status).persisted,
              radio::PersistOutcome::NotPersisted);
    EXPECT_EQ(rig.seams.crystal.powerUp().bias.value(),
              radio_test::kAppliedBias);
    EXPECT_EQ(rig.seams.crystal.current().origin,
              radio::CrystalOrigin::Default);
}

// uses-cert: stamp GOLD 77FC-2691-2CC1-BC81
TEST(CrystalApplication, WithTheAnalogSideOffChangesNothing)
{
    CalibrationRig rig;
    rig.seams.analog.on = false;
    const auto status = rig.run(applyBias());
    EXPECT_EQ(errorOf(status), radio::XtalError::AnalogOff);
    EXPECT_EQ(rig.chip.transfers(), 0);
    EXPECT_FALSE(rig.seams.store.saved.has_value());
}

// uses-cert: stamp GOLD 4CEA-BA9D-0234-D1F6
TEST(CrystalApplication, GivesTheFmStationBack)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(radio::command::TuneFm{
                            radio_test::station(radio_test::kMidKhz),
                            radio::TuneOrigin::Person})
                    .outcome.has_value());
    const auto status = rig.run(applyBias());
    EXPECT_EQ(reportOf(status).restore, radio::RestoreOutcome::Restored);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::Booted);
}

// uses-cert: stamp GOLD 2265-80B5-AF0C-8A26
TEST(CrystalApplication, GivesTheFmStationBackAfterAFailedBoot)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(radio::command::TuneFm{
                            radio_test::station(radio_test::kMidKhz),
                            radio::TuneOrigin::Person})
                    .outcome.has_value());
    const auto tuned = fmTunes(rig);
    refuseTheNewBias(rig);
    EXPECT_EQ(errorOf(rig.run(applyBias())), radio::XtalError::BootFailed);
    EXPECT_EQ(fmTunes(rig), tuned + 1);
}
