// uses-cert: stamp-file GOLD 64F1-F0F0-8D11-813A
/// @file
/// Tests of the diagnostic check of the crystal.

#include <gtest/gtest.h>

#include "../radio_health/xtal_member_values.hpp"
#include "radio_api/xtal_diag.hpp"
#include "xtal_diag_values.hpp"

// uses-cert: stamp GOLD 3953-CEDB-6AA2-26AF
TEST(XtalDiag, FailsOnACorruptRecord)
{
    const auto check =
        radio_api::xtalDiagCheck(radio_health_test::kEepromCrystal);
    EXPECT_EQ(check.name, "xtal");
    EXPECT_EQ(check.outcome, api::CheckOutcome::MeasuredFailed);
    EXPECT_EQ(check.detail, "19199750 eeprom nvs=corrupt u1=valid");
}

// uses-cert: stamp GOLD 8054-E09B-B889-7B0D
TEST(XtalDiag, FitsTheLongestDetail)
{
    const auto check =
        radio_api::xtalDiagCheck(radio_health_test::kBrokenCrystal);
    EXPECT_LE(check.detail.size(), radio_api_test::kMaxDetail);
}

// uses-cert: stamp GOLD 170E-73AA-D1BB-EC14
TEST(XtalDiag, PassesOnAbsentRecords)
{
    const auto check =
        radio_api::xtalDiagCheck(radio_api_test::kFactoryCrystal);
    EXPECT_EQ(check.outcome, api::CheckOutcome::MeasuredOk);
    EXPECT_EQ(check.detail, "19200000 default nvs=absent u1=absent");
}
