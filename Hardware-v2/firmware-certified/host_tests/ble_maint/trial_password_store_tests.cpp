// uses-cert: stamp-file GOLD E5B1-1E0F-3C9B-23DC
/// @file
/// Host tests of the store the BLE service of the trial image reads: the
/// three modes with and without a stored password, the random record built
/// once, and a store that never writes.

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "ble_maint/ble_trial_switch.hpp"
#include "ble_maint/ephemeral_record.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "ble_maint/trial_password_store.hpp"
#include "ble_trial_test_constants.hpp"
#include "fake_password_store.hpp"
#include "trial_rig.hpp"

namespace {

using ble_maint::BleTrialMode;
using ble_maint::PasswordRecord;
using ble_maint::StoreError;
using ble_maint_test::kApprovedOffLimit;
using ble_maint_test::kSetAt;
using Loaded = std::expected<std::optional<PasswordRecord>, StoreError>;

/// Password of the stored record: plainly fake.
constexpr char kStoredText[] = "fake-stored-password";

/// The bytes of the loaded record; empty when there is none or an error.
// uses-cert: stamp GOLD 789E-50A2-8C87-E866
std::vector<std::uint8_t> bytesOf(const Loaded& loaded)
{
    if (!loaded || !loaded->has_value()) {
        return {};
    }
    return (*loaded)->serialize();
}

/// The error of the load, or nothing when it worked.
// uses-cert: stamp GOLD C2F6-41E6-50F1-E1F8
std::optional<StoreError> errorOf(const Loaded& loaded)
{
    if (loaded) {
        return std::nullopt;
    }
    return loaded.error();
}

}  // namespace

/// Fixture: a trial store over a fake real store and fake crypto.
// uses-cert: stamp GOLD E363-74D6-6FAC-F2E5
class TrialStoreFixture : public ::testing::Test {
protected:
    /// Stores a record in the real store, as the password route would.
    // uses-cert: stamp GOLD AD94-C98F-B8AA-A221
    void storePassword()
    {
        stored_ = crypto_.recordOf(kStoredText);
        real_.store.hold(*stored_);
    }

    /// Sets the switch at the instant of the clock.
    // uses-cert: stamp GOLD 9A39-957E-435B-A255
    void setMode(BleTrialMode mode) { trial_.set(mode, clock_.now()); }

    /// The bytes of the stored record.
    // uses-cert: stamp GOLD 9DC2-1C9E-C056-38F3
    std::vector<std::uint8_t> storedBytes() const
    {
        return stored_->serialize();
    }

    /// Prepares the random record, as the route does before On.
    // uses-cert: stamp GOLD B831-1E0A-7EF4-D401
    void prepareRandom() { ASSERT_TRUE(ephemeral_.prepare().has_value()); }

    ble_maint_test::TrialRealStore real_;
    ble_maint_test::TrialCrypto crypto_;
    ble_maint_test::FakeClock clock_;
    ble_maint::BleTrialSwitch trial_;
    ble_maint::EphemeralRecord ephemeral_{crypto_.factory, crypto_.random};
    ble_maint::TrialPasswordStore store_{ble_maint::TrialStoreParts{
        real_.store, trial_, ephemeral_, clock_}};
    std::optional<PasswordRecord> stored_;
};

// uses-cert: stamp GOLD 8EE1-F4C5-4B35-F29A
TEST_F(TrialStoreFixture, NormalWithoutPasswordGivesNone)
{
    const Loaded loaded = store_.load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_FALSE(loaded->has_value());
    EXPECT_EQ(real_.log.loads, 1U);
}

// uses-cert: stamp GOLD EDAE-CB65-B037-7D06
TEST_F(TrialStoreFixture, NormalWithPasswordGivesTheStoredRecord)
{
    storePassword();

    const Loaded loaded = store_.load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(bytesOf(loaded), storedBytes());
}

// uses-cert: stamp GOLD 584F-FFAD-76A8-D402
TEST_F(TrialStoreFixture, NormalPassesTheErrorOfTheRealStore)
{
    real_.store.failLoadWith(StoreError::Corrupt);

    EXPECT_EQ(errorOf(store_.load()), StoreError::Corrupt);
}

// uses-cert: stamp GOLD 8434-9076-3F81-42DF
TEST_F(TrialStoreFixture, OffWithPasswordGivesNone)
{
    storePassword();
    setMode(BleTrialMode::Off);

    const Loaded loaded = store_.load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_FALSE(loaded->has_value());
}

// uses-cert: stamp GOLD 9744-AFAC-9471-6DE1
TEST_F(TrialStoreFixture, OffWithoutPasswordGivesNone)
{
    setMode(BleTrialMode::Off);

    const Loaded loaded = store_.load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_FALSE(loaded->has_value());
}

// uses-cert: stamp GOLD A8D7-989C-03CD-8029
TEST_F(TrialStoreFixture, OffEndsAtTheLimitAndTheStoredRecordIsBack)
{
    storePassword();
    clock_.setUptime(kSetAt);
    setMode(BleTrialMode::Off);
    clock_.setUptime(kSetAt + kApprovedOffLimit);

    EXPECT_EQ(bytesOf(store_.load()), storedBytes());
}

// uses-cert: stamp GOLD AD7B-41A9-4C34-8576
TEST_F(TrialStoreFixture, OnWithPasswordGivesTheStoredRecord)
{
    storePassword();
    prepareRandom();
    setMode(BleTrialMode::On);

    EXPECT_EQ(bytesOf(store_.load()), storedBytes());
}

// uses-cert: stamp GOLD 3823-F1F1-77ED-B455
TEST_F(TrialStoreFixture, OnWithoutPasswordGivesTheRandomRecord)
{
    prepareRandom();
    setMode(BleTrialMode::On);

    const Loaded loaded = store_.load();

    EXPECT_EQ(bytesOf(loaded), ephemeral_.record()->serialize());
    EXPECT_FALSE(real_.store.held().has_value());
}

// uses-cert: stamp GOLD AE03-376D-46A9-A526
TEST_F(TrialStoreFixture, OnBuildsNothingOnTheBleTask)
{
    setMode(BleTrialMode::On);
    const std::size_t hashes = crypto_.log.calls;

    EXPECT_EQ(errorOf(store_.load()), StoreError::ReadFailed);
    EXPECT_EQ(errorOf(store_.load()), StoreError::ReadFailed);
    EXPECT_EQ(crypto_.log.calls, hashes);
}

// uses-cert: stamp GOLD 62B0-B31C-6A9C-5EB7
TEST_F(TrialStoreFixture, OnWithAnUnreadableStoreGivesTheRandomRecord)
{
    prepareRandom();
    real_.store.failLoadWith(StoreError::ReadFailed);
    setMode(BleTrialMode::On);

    EXPECT_EQ(bytesOf(store_.load()), ephemeral_.record()->serialize());
}

// uses-cert: stamp GOLD EC23-E965-1B19-6353
TEST_F(TrialStoreFixture, AStoredPasswordLaterSavedWinsOverTheRandomOne)
{
    prepareRandom();
    setMode(BleTrialMode::On);
    const Loaded random = store_.load();
    storePassword();

    EXPECT_EQ(bytesOf(store_.load()), storedBytes());
    EXPECT_NE(bytesOf(random), storedBytes());
}

// uses-cert: stamp GOLD C581-6F25-2BAB-0506
TEST_F(TrialStoreFixture, SaveIsRefusedAndTheRealStoreIsUntouched)
{
    storePassword();
    const PasswordRecord other = crypto_.recordOf(kStoredText);

    const auto saved = store_.save(other);

    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), StoreError::WriteFailed);
    EXPECT_EQ(real_.store.held()->serialize(), storedBytes());
    EXPECT_EQ(real_.log.saves, 0U);
}

