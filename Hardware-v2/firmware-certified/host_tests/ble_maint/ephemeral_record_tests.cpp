// uses-cert: stamp-file GOLD C2A1-DD8D-81EB-3786
/// @file
/// Host tests of the record of the random password of the trial image: built
/// once, from the random bytes, published only when complete, tried again
/// after a failure.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include <gtest/gtest.h>

#include "ble_maint/ephemeral_record.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_trial_test_constants.hpp"
#include "trial_rig.hpp"

namespace {

using ble_maint::StoreError;

/// Random source that fails at its first fill only, then gives ones.
// uses-cert: stamp GOLD 808D-1A60-A264-6426
class FirstFillFails final : public ble_maint::IRandomSource {
public:
    /// Fails the first time, then fills with ones.
    // uses-cert: stamp GOLD A15C-8841-FD45-7F9D
    std::expected<void, ble_maint::RandomError> fill(
        std::span<std::uint8_t> bytes) override
    {
        ++fills_;
        if (fills_ == 1) {
            return std::unexpected(ble_maint::RandomError::Unavailable);
        }
        std::fill(bytes.begin(), bytes.end(), std::uint8_t{1});
        return {};
    }

private:
    std::size_t fills_ = 0;
};

}  // namespace

/// Fixture: the record over the fake crypto.
// uses-cert: stamp GOLD EEBC-24B5-C903-1D73
class EphemeralFixture : public ::testing::Test {
protected:
    ble_maint_test::TrialCrypto crypto_;
    ble_maint::EphemeralRecord ephemeral_{crypto_.factory, crypto_.random};
};

// uses-cert: stamp GOLD AFC5-67B4-9925-2C97
TEST_F(EphemeralFixture, ThereIsNoRecordBeforePrepare)
{
    EXPECT_EQ(ephemeral_.record(), nullptr);
    EXPECT_EQ(crypto_.log.calls, 0U);
}

// uses-cert: stamp GOLD 1216-B2C1-17BF-AA27
TEST_F(EphemeralFixture, PrepareBuildsTheRecordOnce)
{
    ASSERT_TRUE(ephemeral_.prepare().has_value());
    const ble_maint::PasswordRecord* first = ephemeral_.record();
    ASSERT_NE(first, nullptr);
    const auto bytes = first->serialize();

    ASSERT_TRUE(ephemeral_.prepare().has_value());

    EXPECT_EQ(crypto_.log.calls, 1U);
    ASSERT_NE(ephemeral_.record(), nullptr);
    EXPECT_EQ(ephemeral_.record()->serialize(), bytes);
}

// uses-cert: stamp GOLD 0D2D-AF9D-6487-682D
TEST_F(EphemeralFixture, ThePasswordIsDrawnFromTheRandomBytes)
{
    ASSERT_TRUE(ephemeral_.prepare().has_value());

    const auto& hash = ephemeral_.record()->hash();
    const auto expected = ble_maint::MaintenancePassword::create(
                              ble_maint_test::kPasswordOfOnes)
                              .value();
    EXPECT_EQ(hash.hash,
              ble_maint_test::FakeHasher::mixed(expected, hash.salt));
}

// uses-cert: stamp GOLD 3315-8CFD-0340-34C7
TEST_F(EphemeralFixture, ARecordThatFailsIsReadFailedAndTriedAgain)
{
    crypto_.math.fail();

    const auto first = ephemeral_.prepare();
    const auto second = ephemeral_.prepare();

    ASSERT_FALSE(first.has_value());
    EXPECT_EQ(first.error(), StoreError::ReadFailed);
    EXPECT_FALSE(second.has_value());
    EXPECT_EQ(ephemeral_.record(), nullptr);
    EXPECT_EQ(crypto_.log.calls, 2U);
}

// uses-cert: stamp GOLD B083-0440-CA1E-C659
TEST_F(EphemeralFixture, ARandomSourceThatFailsGivesNoRecord)
{
    crypto_.random.fail();

    EXPECT_FALSE(ephemeral_.prepare().has_value());
    EXPECT_EQ(ephemeral_.record(), nullptr);
}

// uses-cert: stamp GOLD 2006-A730-2196-6217
TEST_F(EphemeralFixture, APasswordThatCannotBeDrawnBuildsNothing)
{
    FirstFillFails random;
    ble_maint::EphemeralRecord ephemeral{crypto_.factory, random};

    EXPECT_FALSE(ephemeral.prepare().has_value());
    EXPECT_EQ(crypto_.log.calls, 0U);
    EXPECT_TRUE(ephemeral.prepare().has_value());
}
