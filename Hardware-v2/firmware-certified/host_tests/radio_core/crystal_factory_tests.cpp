// uses-cert: stamp-file GOLD F44D-306B-DBEF-8C81
/// @file
/// Host tests of the return of the crystal to the values without the NVS
/// record.

#include <variant>

#include <gtest/gtest.h>

#include "crystal_job_rig.hpp"
#include "radio/crystal_factory.hpp"
#include "xtal_record_values.hpp"

namespace {

using radio_test::CrystalJobRig;

/// The factory command.
// uses-cert: stamp GOLD 79F1-DD2F-A6DF-CE06
radio::RadioCommand forget()
{
    return radio::command::Calibration{radio::command::ForgetCrystal{}};
}

/// The values in use a factory answered.
// uses-cert: stamp GOLD 88F4-9B9A-F73D-63C5
radio::ResolvedCrystal inUseOf(const radio::CommandStatus& status)
{
    return std::get<radio::ResolvedCrystal>(**status.calibration);
}

/// Whether two choices of values are the same.
// uses-cert: stamp GOLD 6F4C-5DF4-AC1A-8065
bool same(const radio::ResolvedCrystal& left,
          const radio::ResolvedCrystal& right)
{
    return left.params == right.params && left.origin == right.origin &&
           left.nvs == right.nvs && left.eeprom == right.eeprom;
}

/// The application of the values of the record tests.
// uses-cert: stamp GOLD C070-91D0-792F-85E3
radio::RadioCommand applyRecord()
{
    return radio_test::apply({radio_test::kRecordParams.bias,
                              radio_test::kRecordParams.crystal,
                              radio_test::kRecordParams.trim});
}

}  // namespace

/// The NVS record goes, the values read without it at the start come back,
/// and no chip is touched.
// uses-cert: stamp GOLD FB35-400C-BB4D-52D9
TEST(CrystalFactory, ErasesTheNvsRecordAndPutsTheFallbackInUse)
{
    CrystalJobRig rig;
    ASSERT_TRUE(rig.run(applyRecord()).calibration->has_value());
    ASSERT_EQ(rig.seams.crystal.current().origin, radio::CrystalOrigin::Nvs);
    const std::size_t transfers = rig.chip.transfers();
    const auto status = rig.run(forget());
    EXPECT_TRUE(same(inUseOf(status), radio_test::kFallbackResolved));
    EXPECT_TRUE(
        same(rig.seams.crystal.current(), radio_test::kFallbackResolved));
    EXPECT_EQ(rig.seams.store.erases, 1U);
    EXPECT_EQ(rig.chip.transfers(), transfers);
}

/// An erase that fails changes nothing.
// uses-cert: stamp GOLD F2AE-CF59-2863-ADD2
TEST(CrystalFactory, AFailedEraseChangesNothing)
{
    radio::CrystalSettings settings(radio_test::kBootResolved);
    radio_test::FakeXtalStore store;
    store.saveError = radio::XtalError::SaveFailed;
    radio::CrystalFactory factory(settings, store,
                                  radio_test::kFallbackResolved);
    EXPECT_EQ(factory.run().error(), radio::XtalError::SaveFailed);
    EXPECT_TRUE(same(settings.current(), radio_test::kBootResolved));
}

/// A job holds the radio: Busy, and nothing is erased.
// uses-cert: stamp GOLD A1AA-F020-D77C-6715
TEST(CrystalFactory, WaitsForTheEndOfAJob)
{
    CrystalJobRig rig;
    ASSERT_TRUE(rig.start(radio_test::crystalJob()));
    const auto status = rig.run(forget());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::Busy);
    EXPECT_EQ(rig.seams.store.erases, 0U);
    EXPECT_TRUE(rig.isRunning());
}
