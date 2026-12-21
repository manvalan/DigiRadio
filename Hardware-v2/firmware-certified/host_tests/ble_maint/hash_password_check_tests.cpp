// uses-cert: stamp-file GOLD 6B46-A075-DF3E-BAA2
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
#include "ble_maint/hash_password_check.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_hasher.hpp"
#include "password_test_constants.hpp"

namespace {

using ble_maint::HashError;
using ble_maint::HashPasswordCheck;
using ble_maint::MaintenancePassword;
using ble_maint::PasswordHash;
using ble_maint::PasswordMatch;
using ble_maint::PasswordRecord;
using Salt = std::array<std::uint8_t, ble_maint::kHashSaltBytes>;
using Digest = std::array<std::uint8_t, ble_maint::kPasswordHashBytes>;

/// Passwords of the tests: plainly fake.
constexpr char kStoredText[] = "fake-stored-password";
constexpr char kOtherText[] = "fake-other-password!";

/// What the fake hasher saw: how many calls and the salt of the last one. It
/// lives outside the fake so that the fake's query has no state of its own.
// uses-cert: stamp GOLD 050D-30A8-685D-AFDE
struct HasherLog {
    /// Number of calls so far.
    std::size_t calls = 0;
    /// Salt of the last call.
    Salt lastSalt{};
};

using ble_maint_test::kHashSaltFill;

/// Hasher that mixes the password and the salt in a way that differs for
/// every pair, remembers the salt it got and can fail on demand.
// uses-cert: stamp GOLD 0FF0-0CE2-0C71-0638
class FakeHasher final : public ble_maint::IPasswordHasher {
public:
    /// Writes what it saw in the given log, which must outlive the fake.
    // uses-cert: stamp GOLD 3211-8251-3E92-49F0
    explicit FakeHasher(HasherLog& log) : log_(log) {}

    /// Makes every later derive fail with the given error.
    // uses-cert: stamp GOLD 2D20-07E5-7B67-70B8
    void failWith(HashError error) { failure_ = error; }

    // uses-cert: stamp GOLD 45FB-02FD-F3B2-6331
    std::expected<Digest, HashError> derive(
        const MaintenancePassword& password,
        std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt)
        const override
    {
        ++log_.calls;
        std::copy(salt.begin(), salt.end(), log_.lastSalt.begin());
        if (failure_) {
            return std::unexpected(*failure_);
        }
        return mixed(password, salt);
    }

    /// The digest the fake gives for the password and the salt.
    // uses-cert: stamp GOLD F6B3-A07E-D055-E70B
    static Digest mixed(
        const MaintenancePassword& password,
        std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt)
    {
        Digest digest{};
        const std::string_view text = password.reveal();
        for (std::size_t index = 0; index < digest.size(); ++index) {
            digest[index] = static_cast<std::uint8_t>(
                text[index % text.size()] + salt[index % salt.size()] +
                index);
        }
        return digest;
    }

private:
    HasherLog& log_;
    std::optional<HashError> failure_;
};

/// A record whose hash is the one the fake gives for the stored password.
// uses-cert: stamp GOLD CAAE-A9D2-1473-01D7
PasswordRecord recordOfStoredPassword()
{
    PasswordHash hash{};
    hash.salt.fill(kHashSaltFill);
    const auto password = MaintenancePassword::create(kStoredText).value();
    hash.hash = FakeHasher::mixed(password, hash.salt);
    const std::array<std::uint8_t, ble_maint::kSrpSaltBytes> srpSalt{};
    const std::vector<std::uint8_t> verifier(ble_maint::kSrpSaltBytes, 1);
    return PasswordRecord::make(srpSalt, verifier, hash).value();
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
