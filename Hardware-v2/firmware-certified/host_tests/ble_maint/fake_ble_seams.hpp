// uses-cert: stamp-file GOLD 9934-49CE-970C-9144
/// @file
/// Fakes of the crypto and random seams of the maintenance link, shared by
/// the tests. Each keeps its state in an external log or in its own fields.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_hasher.hpp"
#include "ble_maint/pbkdf2_iterations.hpp"
#include "ble_maint/random_source.hpp"
#include "ble_maint/srp_math.hpp"
#include "iteration_test_constants.hpp"
#include "password_test_constants.hpp"

namespace ble_maint_test {

using ble_maint::HashError;
using ble_maint::MaintenancePassword;
using Salt = std::array<std::uint8_t, ble_maint::kHashSaltBytes>;
using Digest = std::array<std::uint8_t, ble_maint::kPasswordHashBytes>;

/// An accepted iteration count that is not the default.
// uses-cert: stamp GOLD B271-ACDB-944F-3BB8
inline ble_maint::Pbkdf2Iterations otherIterations()
{
    return ble_maint::Pbkdf2Iterations::make(
               core::Id<ble_maint::IterationsTag>{kOtherIterations})
        .value();
}

/// What the fake hasher saw: how many calls, and the salt and iterations of
/// the last one. It
/// lives outside the fake so that the fake's query has no state of its own.
// uses-cert: stamp GOLD 550E-8E2C-D709-2608
struct HasherLog {
    /// Number of calls so far.
    std::size_t calls = 0;
    /// Salt of the last call.
    Salt lastSalt{};
    /// Iterations of the last call, if any.
    std::optional<ble_maint::Pbkdf2Iterations> lastIterations;
};

/// Hasher that mixes password, salt and iterations in a way that tells them
/// apart, remembers what it got and can fail on demand.
// uses-cert: stamp GOLD 5D89-66A1-59F5-48DB
class FakeHasher final : public ble_maint::IPasswordHasher {
public:
    /// Writes what it saw in the given log, which must outlive the fake.
        // uses-cert: stamp GOLD CE53-C756-3989-6995
        explicit FakeHasher(HasherLog& log) : log_(log) {}

    /// Makes every later derive fail with the given error.
        // uses-cert: stamp GOLD F3BE-3091-46FF-2FB4
        void failWith(HashError error) { failure_ = error; }

        // uses-cert: stamp GOLD FBC6-8649-4FC0-D45A
        std::expected<Digest, HashError> derive(
        const MaintenancePassword& password,
        std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt,
        ble_maint::Pbkdf2Iterations iterations) const override
    {
        ++log_.calls;
        std::copy(salt.begin(), salt.end(), log_.lastSalt.begin());
        log_.lastIterations = iterations;
        if (failure_) {
            return std::unexpected(*failure_);
        }
        return mixed(password, salt, iterations);
    }

    /// The digest the fake gives for the password, salt and iterations.
        // uses-cert: stamp GOLD 0EAD-5B0B-D7AF-4841
        static Digest mixed(
        const MaintenancePassword& password,
        std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt,
        ble_maint::Pbkdf2Iterations iterations =
            ble_maint::kDefaultPbkdf2Iterations)
    {
        Digest digest{};
        const std::string_view text = password.reveal();
        for (std::size_t index = 0; index < digest.size(); ++index) {
            digest[index] = static_cast<std::uint8_t>(
                text[index % text.size()] + salt[index % salt.size()] +
                index + iterations.value().value());
        }
        return digest;
    }

private:
    HasherLog& log_;
    std::optional<HashError> failure_;
};

/// SRP math that gives a fixed salt and a verifier of the length it is told.
// uses-cert: stamp GOLD 4D15-E4B7-37FE-7BFB
class FakeSrpMath final : public ble_maint::ISrpMath {
public:
    /// Gives a verifier of the given length from now on.
    // uses-cert: stamp GOLD 8CFA-2E3B-C74C-7726
    void giveVerifierOfLength(std::size_t length) { verifierLength_ = length; }

    /// Fails from now on.
    // uses-cert: stamp GOLD 04D1-94EE-CCA7-CAFF
    void fail() { failing_ = true; }

    /// A salt of repeated bytes and the verifier of the chosen length.
    // uses-cert: stamp GOLD 6380-3C8C-584B-2366
    std::expected<ble_maint::SrpMaterial, ble_maint::SrpError> generate(
        const MaintenancePassword& password) const override
    {
        static_cast<void>(password);
        if (failing_) {
            return std::unexpected(ble_maint::SrpError::GenerateFailed);
        }
        ble_maint::SrpMaterial material{};
        material.salt.fill(kSrpSaltFill);
        material.verifier.assign(verifierLength_, kSrpVerifierFill);
        return material;
    }

private:
    std::size_t verifierLength_ = ble_maint::kSrpSaltBytes;
    bool failing_ = false;
};

/// Random source that gives a different run of bytes at every call.
// uses-cert: stamp GOLD 1A26-1A67-B2BC-E50F
class FakeRandom final : public ble_maint::IRandomSource {
public:
    /// Fails from now on.
    // uses-cert: stamp GOLD F229-F8D8-113C-1AB4
    void fail() { failing_ = true; }

    /// Fills the bytes with the call number, so no two fills are equal.
    // uses-cert: stamp GOLD E8C5-B875-8F76-6F63
    std::expected<void, ble_maint::RandomError> fill(
        std::span<std::uint8_t> bytes) override
    {
        if (failing_) {
            return std::unexpected(ble_maint::RandomError::Unavailable);
        }
        ++calls_;
        std::fill(bytes.begin(), bytes.end(),
                  static_cast<std::uint8_t>(calls_));
        return {};
    }

private:
    std::uint8_t calls_ = 0;
    bool failing_ = false;
};

}  // namespace ble_maint_test
