// uses-cert: stamp-file GOLD 85D5-C3C0-BB49-EA7D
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
// uses-cert: stamp GOLD BC9B-D796-79A8-6B8F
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
// uses-cert: stamp GOLD 4014-1115-D0E1-6CFB
PasswordRecord recordOfStoredPassword()
{
    return recordHashedWith(ble_maint::kDefaultPbkdf2Iterations);
}

}  // namespace

// uses-cert: stamp GOLD BBA2-1B2F-FFA9-CD97
TEST(HashPasswordCheck, TheStoredPasswordMatches)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kStoredText).value();

    EXPECT_EQ(check.matches(password, recordOfStoredPassword()),
              PasswordMatch::Match);
}

// uses-cert: stamp GOLD 51B8-3F92-0E46-57C7
TEST(HashPasswordCheck, AnotherPasswordDoesNotMatch)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kOtherText).value();

    EXPECT_EQ(check.matches(password, recordOfStoredPassword()),
              PasswordMatch::Mismatch);
}

// uses-cert: stamp GOLD 614B-8553-6227-82BB
TEST(HashPasswordCheck, TheHashSaltOfTheRecordIsTheOneUsed)
{
    HasherLog log;
    const FakeHasher hasher(log);
    const HashPasswordCheck check(hasher);
    const auto password = MaintenancePassword::create(kStoredText).value();

    static_cast<void>(check.matches(password, recordOfStoredPassword()));

    EXPECT_EQ(log.lastSalt, recordOfStoredPassword().hash().salt);
}

// uses-cert: stamp GOLD 0088-EE00-42F2-3750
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

// uses-cert: stamp GOLD 32D6-B295-D077-E84E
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

// uses-cert: stamp GOLD F1AF-3579-30A8-6E11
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

// uses-cert: stamp GOLD 533F-1448-275C-1CC9
TEST(ConstantTime, EqualBytesAreEqual)
{
    const Digest first{kHashSaltFill};
    EXPECT_TRUE(ble_maint::constantTimeEqual(first, first));
}

// uses-cert: stamp GOLD 6FE7-2AC8-2A5E-F1E3
TEST(ConstantTime, AnyDifferingByteMakesThemDiffer)
{
    const Digest base{};
    for (std::size_t index = 0; index < base.size(); ++index) {
        Digest other = base;
        other[index] ^= ble_maint_test::kOneBitMask;
        EXPECT_FALSE(ble_maint::constantTimeEqual(base, other)) << index;
    }
}

// uses-cert: stamp GOLD 6DC0-B638-E044-2CAD
TEST(ConstantTime, DifferentLengthsDiffer)
{
    const Digest base{};
    EXPECT_FALSE(ble_maint::constantTimeEqual(
        base, std::span<const std::uint8_t>(base).first(base.size() - 1)));
}
