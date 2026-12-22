// uses-cert: stamp-file GOLD D03D-0B96-390F-375C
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
// uses-cert: stamp GOLD 530A-BC5E-1CF7-D15E
class FactoryFixture : public ::testing::Test {
protected:
    /// Creates the record for the test password.
    // uses-cert: stamp GOLD 8092-A8C2-E839-394B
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

// uses-cert: stamp GOLD BB48-3946-B468-F639
TEST_F(FactoryFixture, TheRecordHoldsTheSrpMaterialOfTheMath)
{
    const auto record = create();

    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->salt()[0], ble_maint_test::kSrpSaltFill);
    EXPECT_EQ(record->verifier().size(), ble_maint::kSrpSaltBytes);
    EXPECT_EQ(record->verifier()[0], ble_maint_test::kSrpVerifierFill);
}

// uses-cert: stamp GOLD D24B-E6CB-13E2-0F6F
TEST_F(FactoryFixture, TheHashIsOfThePasswordWithTheRandomSalt)
{
    const auto record = create();

    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(log_.lastSalt, record->hash().salt);
    const auto password = MaintenancePassword::create(kText).value();
    EXPECT_EQ(record->hash().hash,
              FakeHasher::mixed(password, record->hash().salt));
}

// uses-cert: stamp GOLD BA46-C745-A58F-DED0
TEST_F(FactoryFixture, TwoRecordsOfTheSamePasswordHaveDifferentHashSalts)
{
    const auto first = create();
    const auto second = create();

    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    EXPECT_NE(first->hash().salt, second->hash().salt);
}

// uses-cert: stamp GOLD B853-E78D-E237-84BE
TEST_F(FactoryFixture, ARandomSourceThatFailsStopsBeforeAnyHash)
{
    random_.fail();

    const auto record = create();

    ASSERT_FALSE(record.has_value());
    EXPECT_EQ(record.error(), FactoryError::RandomFailed);
    EXPECT_EQ(log_.calls, 0U);
}

// uses-cert: stamp GOLD 8991-7AC5-A8AD-08F6
TEST_F(FactoryFixture, AHasherThatFailsGivesNoRecord)
{
    hasher_.failWith(ble_maint::HashError::DeriveFailed);

    const auto record = create();

    ASSERT_FALSE(record.has_value());
    EXPECT_EQ(record.error(), FactoryError::HashFailed);
}

// uses-cert: stamp GOLD 25A8-CE5F-D46A-0CDF
TEST_F(FactoryFixture, SrpMathThatFailsGivesNoRecord)
{
    math_.fail();

    const auto record = create();

    ASSERT_FALSE(record.has_value());
    EXPECT_EQ(record.error(), FactoryError::SrpFailed);
}

// uses-cert: stamp GOLD 45A0-2847-DF70-15A8
TEST_F(FactoryFixture, AVerifierOfAnImpossibleLengthIsRefused)
{
    math_.giveVerifierOfLength(0);
    EXPECT_EQ(create().error(), FactoryError::RecordRefused);

    math_.giveVerifierOfLength(ble_maint::kSrpVerifierMaxBytes + 1);
    EXPECT_EQ(create().error(), FactoryError::RecordRefused);
}

// uses-cert: stamp GOLD B30C-F415-1607-4CC3
TEST_F(FactoryFixture, TheDefaultIterationsAreHashedAndStored)
{
    const auto record = create();

    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->hash().iterations, ble_maint::kDefaultPbkdf2Iterations);
    EXPECT_EQ(log_.lastIterations, ble_maint::kDefaultPbkdf2Iterations);
}

// uses-cert: stamp GOLD D1DA-0CA9-4E22-65E3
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
