// uses-cert: stamp-file GOLD 61D6-BB1A-E0D1-5427
/// @file
/// Tests of the diagnostic check of the crystal.

#include <gtest/gtest.h>

#include "../radio_health/xtal_member_values.hpp"
#include "radio_api/xtal_diag.hpp"
#include "xtal_diag_values.hpp"

// uses-cert: stamp GOLD 779F-A4A7-17D6-CDA3
TEST(XtalDiag, FailsOnACorruptRecord)
{
    const auto check =
        radio_api::xtalDiagCheck(radio_health_test::kEepromCrystal);
    EXPECT_EQ(check.name, "xtal");
    EXPECT_EQ(check.outcome, api::CheckOutcome::MeasuredFailed);
    EXPECT_EQ(check.detail, "19199750 eeprom nvs=corrupt u1=valid");
}

// uses-cert: stamp GOLD 3224-5FA9-6852-1B96
TEST(XtalDiag, FitsTheLongestDetail)
{
    const auto check =
        radio_api::xtalDiagCheck(radio_health_test::kBrokenCrystal);
    EXPECT_LE(check.detail.size(), radio_api_test::kMaxDetail);
}

// uses-cert: stamp GOLD BE0D-B842-D38A-AB74
TEST(XtalDiag, PassesOnAbsentRecords)
{
    const auto check =
        radio_api::xtalDiagCheck(radio_api_test::kFactoryCrystal);
    EXPECT_EQ(check.outcome, api::CheckOutcome::MeasuredOk);
    EXPECT_EQ(check.detail, "19200000 default nvs=absent u1=absent");
}
