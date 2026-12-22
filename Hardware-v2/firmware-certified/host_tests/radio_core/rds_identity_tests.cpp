// uses-cert: stamp-file GOLD D034-57C1-B63B-504B
/// @file
/// Host tests of the PI and PTY of a station.

#include <gtest/gtest.h>

#include "radio/rds_identity.hpp"
#include "rds_frames.hpp"

namespace {

/// Gives the identity one group with this PI and block B.
// uses-cert: stamp GOLD 24F3-F4B2-A5A4-821B
void feed(radio::RdsIdentity& identity, std::uint16_t pi,
          std::uint16_t blockB, std::uint8_t errors = 0)
{
    identity.apply(radio_test::groupOf({{pi, blockB, 0, 0}, errors}));
}

}  // namespace

/// Values out of range make nothing.
// uses-cert: stamp GOLD 87C5-5274-D66A-94C0
TEST(RdsValues, RefuseOutOfRange)
{
    EXPECT_FALSE(radio::RdsProgramId::make(0).has_value());
    EXPECT_FALSE(
        radio::ProgrammeType::make(radio_test::kBeyondPty).has_value());
    EXPECT_EQ(radio::ProgrammeType::make(radio_test::kPtyTen)->value(),
              radio_test::kPtyTen);
}

/// One group alone confirms nothing; two equal ones do.
// uses-cert: stamp GOLD A800-1D2A-D42D-7977
TEST(RdsIdentity, NeedsTwoEqualReads)
{
    radio::RdsIdentity identity;
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    EXPECT_FALSE(identity.programId().has_value());
    EXPECT_FALSE(identity.programmeType().has_value());
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock,
         radio_test::kBleACorrected);
    ASSERT_TRUE(identity.programId().has_value());
    EXPECT_EQ(identity.programId()->value(), radio_test::kPi);
    ASSERT_TRUE(identity.programmeType().has_value());
    EXPECT_EQ(identity.programmeType()->value(), radio_test::kPtyTen);
}

/// Two different reads confirm nothing and keep what was confirmed.
// uses-cert: stamp GOLD ECD8-6320-9196-CFF7
TEST(RdsIdentity, DifferentReadsDoNotConfirm)
{
    radio::RdsIdentity identity;
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    feed(identity, radio_test::kOtherPi, radio_test::kPtyFifteenBlock);
    EXPECT_FALSE(identity.programId().has_value());
    feed(identity, radio_test::kOtherPi, radio_test::kPtyFifteenBlock);
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    ASSERT_TRUE(identity.programId().has_value());
    EXPECT_EQ(identity.programId()->value(), radio_test::kOtherPi);
}

/// A badly corrected block is not a read; a PI of zero neither.
// uses-cert: stamp GOLD CFBE-64D5-01D9-BAFD
TEST(RdsIdentity, IgnoresRejectedAndZero)
{
    radio::RdsIdentity identity;
    feed(identity, radio_test::kPi, 0, radio_test::kBleAHeavy);
    feed(identity, radio_test::kPi, 0, radio_test::kBleAHeavy);
    feed(identity, 0, 0);
    feed(identity, 0, 0);
    EXPECT_FALSE(identity.programId().has_value());
}

/// reset() forgets the station, the pending read too.
// uses-cert: stamp GOLD C0FF-3D5D-97B4-9E60
TEST(RdsIdentity, ResetForgets)
{
    radio::RdsIdentity identity;
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    identity.reset();
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    EXPECT_FALSE(identity.programId().has_value());
}
