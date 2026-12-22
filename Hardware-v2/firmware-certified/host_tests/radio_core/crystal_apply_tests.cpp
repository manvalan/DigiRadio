// uses-cert: stamp-file GOLD C7F9-2F1F-50D5-C5F9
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
// uses-cert: stamp GOLD 6A57-005C-02BC-321C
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
// uses-cert: stamp GOLD FC64-A55B-3817-21B6
std::ptrdiff_t fmTunes(const CalibrationRig& rig)
{
    return std::ranges::count(rig.opcodes(),
                              std::uint32_t{radio_test::kSeenFmTune});
}

}  // namespace

// uses-cert: stamp GOLD F4A0-A2BA-BD81-E342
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

// uses-cert: stamp GOLD FDB8-8E59-4D8F-E77E
TEST(CrystalApplication, KeepsTheValuesLeftOut)
{
    CalibrationRig rig;
    const auto applied = reportOf(rig.run(applyBias())).applied;
    EXPECT_EQ(applied.bias.value(), radio_test::kAppliedBias);
    EXPECT_EQ(applied.crystal, radio_test::kBootParams.crystal);
    EXPECT_EQ(applied.trim, radio_test::kBootParams.trim);
}

// uses-cert: stamp GOLD 7451-ACCB-4FA8-54A2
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

// uses-cert: stamp GOLD 0771-AD89-70E2-E011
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

// uses-cert: stamp GOLD 1149-92CC-DB8F-8C74
TEST(CrystalApplication, WithTheAnalogSideOffChangesNothing)
{
    CalibrationRig rig;
    rig.seams.analog.on = false;
    const auto status = rig.run(applyBias());
    EXPECT_EQ(errorOf(status), radio::XtalError::AnalogOff);
    EXPECT_EQ(rig.chip.transfers(), 0);
    EXPECT_FALSE(rig.seams.store.saved.has_value());
}

// uses-cert: stamp GOLD C7BD-850D-186D-2877
TEST(CrystalApplication, GivesTheFmStationBack)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(radio::command::TuneFm{
                            radio_test::station(radio_test::kMidKhz)})
                    .outcome.has_value());
    const auto status = rig.run(applyBias());
    EXPECT_EQ(reportOf(status).restore, radio::RestoreOutcome::Restored);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::Booted);
}

// uses-cert: stamp GOLD D9D4-FD17-16B8-CC22
TEST(CrystalApplication, GivesTheFmStationBackAfterAFailedBoot)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(radio::command::TuneFm{
                            radio_test::station(radio_test::kMidKhz)})
                    .outcome.has_value());
    const auto tuned = fmTunes(rig);
    refuseTheNewBias(rig);
    EXPECT_EQ(errorOf(rig.run(applyBias())), radio::XtalError::BootFailed);
    EXPECT_EQ(fmTunes(rig), tuned + 1);
}
