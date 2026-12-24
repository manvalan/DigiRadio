// uses-cert: stamp-file GOLD 508A-0BAA-3AE6-E7ED
/// @file
/// Host tests of the PI and PTY of a station.

#include <gtest/gtest.h>

#include "radio/rds_identity.hpp"
#include "rds_frames.hpp"

namespace {

/// Gives the identity one group with this PI and block B.
// uses-cert: stamp GOLD DB07-C1BF-06F6-AD3A
void feed(radio::RdsIdentity& identity, std::uint16_t pi,
          std::uint16_t blockB, std::uint8_t errors = 0)
{
    identity.apply(radio_test::groupOf({{pi, blockB, 0, 0}, errors}));
}

}  // namespace

/// Values out of range make nothing.
// uses-cert: stamp GOLD B578-6F93-0564-4CEE
TEST(RdsValues, RefuseOutOfRange)
{
    EXPECT_FALSE(radio::RdsProgramId::make(0).has_value());
    EXPECT_FALSE(
        radio::ProgrammeType::make(radio_test::kBeyondPty).has_value());
    EXPECT_EQ(radio::ProgrammeType::make(radio_test::kPtyTen)->value(),
              radio_test::kPtyTen);
}

/// One group alone confirms nothing; two equal ones do.
// uses-cert: stamp GOLD 9CAB-A824-E776-7F2D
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
// uses-cert: stamp GOLD 793D-BD04-B0DE-0FAF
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
// uses-cert: stamp GOLD A963-302E-7753-47A5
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
// uses-cert: stamp GOLD 8C09-7318-B818-E572
TEST(RdsIdentity, ResetForgets)
{
    radio::RdsIdentity identity;
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    identity.reset();
    feed(identity, radio_test::kPi, radio_test::kPtyTenBlock);
    EXPECT_FALSE(identity.programId().has_value());
}
