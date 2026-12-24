// uses-cert: stamp-file GOLD 0083-1F0B-5571-F517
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
// uses-cert: stamp GOLD 5CF2-A595-0744-25B3
inline ble_maint::Pbkdf2Iterations otherIterations()
{
    return ble_maint::Pbkdf2Iterations::make(
               core::Id<ble_maint::IterationsTag>{kOtherIterations})
        .value();
}

/// What the fake hasher saw: how many calls, and the salt and iterations of
/// the last one. It
/// lives outside the fake so that the fake's query has no state of its own.
// uses-cert: stamp GOLD C95D-3CDE-DA1B-3700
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
// uses-cert: stamp GOLD EEC9-B1DB-A931-186E
class FakeHasher final : public ble_maint::IPasswordHasher {
public:
    /// Writes what it saw in the given log, which must outlive the fake.
        // uses-cert: stamp GOLD B9F7-0E08-60BF-B8F4
        explicit FakeHasher(HasherLog& log) : log_(log) {}

    /// Makes every later derive fail with the given error.
        // uses-cert: stamp GOLD 640B-F70D-F127-7767
        void failWith(HashError error) { failure_ = error; }

        // uses-cert: stamp GOLD 394A-FA49-B64F-BDD5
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
        // uses-cert: stamp GOLD 0018-8EA6-754E-613C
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
// uses-cert: stamp GOLD 13F7-C3F4-E01E-C73B
class FakeSrpMath final : public ble_maint::ISrpMath {
public:
    /// Gives a verifier of the given length from now on.
    // uses-cert: stamp GOLD FB92-A9A2-1A89-5398
    void giveVerifierOfLength(std::size_t length) { verifierLength_ = length; }

    /// Fails from now on.
    // uses-cert: stamp GOLD D82C-7568-BC0B-AA85
    void fail() { failing_ = true; }

    /// A salt of repeated bytes and the verifier of the chosen length.
    // uses-cert: stamp GOLD D74F-D90D-0904-6C34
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
// uses-cert: stamp GOLD 3529-92B3-774C-39B2
class FakeRandom final : public ble_maint::IRandomSource {
public:
    /// Fails from now on.
    // uses-cert: stamp GOLD 6A6D-D37D-8568-1B27
    void fail() { failing_ = true; }

    /// Fills the bytes with the call number, so no two fills are equal.
    // uses-cert: stamp GOLD D4AF-D080-147B-7376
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
