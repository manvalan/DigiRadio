// uses-cert: stamp-file GOLD F7BB-BAFD-9B62-3536
/// @file
/// Host tests of the factory that builds the record of a new password from
/// the SRP math, the random source and the hasher.

#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "fake_ble_seams.hpp"
#include "password_test_constants.hpp"

namespace {

using ble_maint::FactoryError;
using ble_maint::MaintenancePassword;
using ble_maint::PasswordRecordFactory;
using ble_maint_test::FakeHasher;
using ble_maint_test::FakeRandom;
using ble_maint_test::FakeSrpMath;
using ble_maint_test::HasherLog;

/// Password of the tests: plainly fake.
constexpr char kText[] = "fake-new-password";

}  // namespace

/// Fixture: a factory over the fakes.
// uses-cert: stamp GOLD 6B5F-A006-69C1-FB78
class FactoryFixture : public ::testing::Test {
protected:
    /// Creates the record for the test password.
    // uses-cert: stamp GOLD 376C-75B5-AA10-B083
    std::expected<ble_maint::PasswordRecord, FactoryError> create()
    {
        const auto password = MaintenancePassword::create(kText).value();
        return factory_.create(password);
    }

    HasherLog log_;
    FakeHasher hasher_{log_};
    FakeSrpMath math_;
    FakeRandom random_;
    PasswordRecordFactory factory_{math_, hasher_, random_};
};

// uses-cert: stamp GOLD BBB7-7C8C-0126-3D60
TEST_F(FactoryFixture, TheRecordHoldsTheSrpMaterialOfTheMath)
{
    const auto record = create();

    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->salt()[0], ble_maint_test::kSrpSaltFill);
    EXPECT_EQ(record->verifier().size(), ble_maint::kSrpSaltBytes);
    EXPECT_EQ(record->verifier()[0], ble_maint_test::kSrpVerifierFill);
}

// uses-cert: stamp GOLD 4BA2-CFB8-8553-B77C
TEST_F(FactoryFixture, TheHashIsOfThePasswordWithTheRandomSalt)
{
    const auto record = create();

    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(log_.lastSalt, record->hash().salt);
    const auto password = MaintenancePassword::create(kText).value();
    EXPECT_EQ(record->hash().hash,
              FakeHasher::mixed(password, record->hash().salt));
}

// uses-cert: stamp GOLD F4CE-6650-2E69-2352
TEST_F(FactoryFixture, TwoRecordsOfTheSamePasswordHaveDifferentHashSalts)
{
    const auto first = create();
    const auto second = create();

    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    EXPECT_NE(first->hash().salt, second->hash().salt);
}

// uses-cert: stamp GOLD D476-0B52-E7B5-3196
TEST_F(FactoryFixture, ARandomSourceThatFailsStopsBeforeAnyHash)
{
    random_.fail();

    const auto record = create();

    ASSERT_FALSE(record.has_value());
    EXPECT_EQ(record.error(), FactoryError::RandomFailed);
    EXPECT_EQ(log_.calls, 0U);
}

// uses-cert: stamp GOLD 6AEA-75E7-242B-844D
TEST_F(FactoryFixture, AHasherThatFailsGivesNoRecord)
{
    hasher_.failWith(ble_maint::HashError::DeriveFailed);

    const auto record = create();

    ASSERT_FALSE(record.has_value());
    EXPECT_EQ(record.error(), FactoryError::HashFailed);
}

// uses-cert: stamp GOLD 3457-16E4-8C6F-7B7E
TEST_F(FactoryFixture, SrpMathThatFailsGivesNoRecord)
{
    math_.fail();

    const auto record = create();

    ASSERT_FALSE(record.has_value());
    EXPECT_EQ(record.error(), FactoryError::SrpFailed);
}

// uses-cert: stamp GOLD C359-19D1-F26C-4A2E
TEST_F(FactoryFixture, AVerifierOfAnImpossibleLengthIsRefused)
{
    math_.giveVerifierOfLength(0);
    EXPECT_EQ(create().error(), FactoryError::RecordRefused);

    math_.giveVerifierOfLength(ble_maint::kSrpVerifierMaxBytes + 1);
    EXPECT_EQ(create().error(), FactoryError::RecordRefused);
}

// uses-cert: stamp GOLD DF8B-6030-2729-C16E
TEST_F(FactoryFixture, TheDefaultIterationsAreHashedAndStored)
{
    const auto record = create();

    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->hash().iterations, ble_maint::kDefaultPbkdf2Iterations);
    EXPECT_EQ(log_.lastIterations, ble_maint::kDefaultPbkdf2Iterations);
}

// uses-cert: stamp GOLD DECC-0FBC-B44D-40CC
TEST_F(FactoryFixture, TheInjectedIterationsAreHashedAndStored)
{
    const PasswordRecordFactory factory{math_, hasher_, random_,
                                        ble_maint_test::otherIterations()};
    const auto password = MaintenancePassword::create(kText).value();

    const auto record = factory.create(password);

    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->hash().iterations, ble_maint_test::otherIterations());
    EXPECT_EQ(log_.lastIterations, ble_maint_test::otherIterations());
}
