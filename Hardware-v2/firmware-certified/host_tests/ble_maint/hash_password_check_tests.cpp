// uses-cert: stamp-file GOLD E7F2-F852-BBCB-B05B
/// @file
/// Host tests of the current-password check: the hash of the given password,
/// with the salt of the record, must equal the stored hash, compared in
/// constant time; any failure of the hasher refuses.

#include <array>
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "ble_maint/constant_time.hpp"
#include "fake_ble_seams.hpp"
#include "ble_maint/hash_password_check.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_hasher.hpp"
#include "iteration_test_constants.hpp"
#include "password_test_constants.hpp"

namespace {

using ble_maint::HashError;
using ble_maint::HashPasswordCheck;
using ble_maint::MaintenancePassword;
using ble_maint::PasswordHash;
using ble_maint::PasswordMatch;
using ble_maint::PasswordRecord;
using ble_maint_test::Digest;
using ble_maint_test::FakeHasher;
using ble_maint_test::HasherLog;
using ble_maint_test::Salt;

/// Passwords of the tests: plainly fake.
constexpr char kStoredText[] = "fake-stored-password";
constexpr char kOtherText[] = "fake-other-password!";

using ble_maint_test::kHashSaltFill;

/// A record whose hash is the one the fake gives for the stored password
/// after that many iterations.
// uses-cert: stamp GOLD FF68-2B6F-D8A3-A981
PasswordRecord recordHashedWith(ble_maint::Pbkdf2Iterations iterations)
{
    PasswordHash hash{{}, {}, iterations};
    hash.salt.fill(kHashSaltFill);
    const auto password = MaintenancePassword::create(kStoredText).value();
    hash.hash = FakeHasher::mixed(password, hash.salt, iterations);
    const std::array<std::uint8_t, ble_maint::kSrpSaltBytes> srpSalt{};
    const std::vector<std::uint8_t> verifier(ble_maint::kSrpSaltBytes, 1);
    return PasswordRecord::make(srpSalt, verifier, hash).value();
}

/// The record of the stored password with the default iterations.
// uses-cert: stamp GOLD 62A9-BF87-EB97-A947
PasswordRecord recordOfStoredPassword()
{
    return recordHashedWith(ble_maint::kDefaultPbkdf2Iterations);
}

}  // namespace

// uses-cert: stamp GOLD F90D-A13D-9A17-908E
TEST(HashPasswordCheck, TheStoredPasswordMatches)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kStoredText).value();

    EXPECT_EQ(check.matches(password, recordOfStoredPassword()),
              PasswordMatch::Match);
}

// uses-cert: stamp GOLD 0B27-653C-E092-681A
TEST(HashPasswordCheck, AnotherPasswordDoesNotMatch)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kOtherText).value();

    EXPECT_EQ(check.matches(password, recordOfStoredPassword()),
              PasswordMatch::Mismatch);
}

// uses-cert: stamp GOLD EF4E-FCDE-7DA5-EAD6
TEST(HashPasswordCheck, TheHashSaltOfTheRecordIsTheOneUsed)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kStoredText).value();

    static_cast<void>(check.matches(password, recordOfStoredPassword()));

    EXPECT_EQ(log.lastSalt, recordOfStoredPassword().hash().salt);
}

// uses-cert: stamp GOLD 29CC-BC0A-AAD0-3102
TEST(HashPasswordCheck, AHasherThatFailsRefusesTheMatch)
{
    HasherLog log;
    FakeHasher hasher(log);
    hasher.failWith(HashError::DeriveFailed);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kStoredText).value();

    EXPECT_EQ(check.matches(password, recordOfStoredPassword()),
              PasswordMatch::Mismatch);
    EXPECT_EQ(log.calls, 1U);
}

// uses-cert: stamp GOLD 9878-1E1E-D2CD-364C
TEST(HashPasswordCheck, ThePasswordOfALegacyRecordStillMatches)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password =
        MaintenancePassword::create(ble_maint_test::kLegacyPassword).value();
    const auto record =
        PasswordRecord::parse(ble_maint_test::kLegacyRecord);
    ASSERT_TRUE(record.has_value());

    EXPECT_EQ(check.matches(password, *record), PasswordMatch::Match);
}

// uses-cert: stamp GOLD 4FB5-CDC5-217E-3E5A
TEST(HashPasswordCheck, TheHasherGetsTheIterationsOfTheRecord)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kStoredText).value();
    const auto record = recordHashedWith(ble_maint_test::otherIterations());

    EXPECT_EQ(check.matches(password, record), PasswordMatch::Match);
    EXPECT_EQ(log.lastIterations, record.hash().iterations);
}

// uses-cert: stamp GOLD 9E72-7D5F-47A0-37FA
TEST(ConstantTime, EqualBytesAreEqual)
{
    const Digest first{kHashSaltFill};
    EXPECT_TRUE(ble_maint::constantTimeEqual(first, first));
}

// uses-cert: stamp GOLD 63CE-6435-9118-B1A7
TEST(ConstantTime, AnyDifferingByteMakesThemDiffer)
{
    const Digest base{};
    for (std::size_t index = 0; index < base.size(); ++index) {
        Digest other = base;
        other[index] ^= ble_maint_test::kOneBitMask;
        EXPECT_FALSE(ble_maint::constantTimeEqual(base, other)) << index;
    }
}

// uses-cert: stamp GOLD 1956-9F05-7761-AEFA
TEST(ConstantTime, DifferentLengthsDiffer)
{
    const Digest base{};
    EXPECT_FALSE(ble_maint::constantTimeEqual(
        base, std::span<const std::uint8_t>(base).first(base.size() - 1)));
}
