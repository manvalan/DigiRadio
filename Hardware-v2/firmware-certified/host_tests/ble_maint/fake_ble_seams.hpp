// uses-cert: stamp-file GOLD 0B80-206E-469C-3439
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

namespace ble_maint_test {

using ble_maint::HashError;
using ble_maint::MaintenancePassword;
using Salt = std::array<std::uint8_t, ble_maint::kHashSaltBytes>;
using Digest = std::array<std::uint8_t, ble_maint::kPasswordHashBytes>;

/// What the fake hasher saw: how many calls and the salt of the last one. It
/// lives outside the fake so that the fake's query has no state of its own.
// uses-cert: stamp GOLD 29F6-E52E-E5C6-D396
struct HasherLog {
    /// Number of calls so far.
    std::size_t calls = 0;
    /// Salt of the last call.
    Salt lastSalt{};
};

/// Hasher that mixes the password and the salt in a way that differs for
/// every pair, remembers the salt it got and can fail on demand.
// uses-cert: stamp GOLD 880B-2066-4083-36CD
class FakeHasher final : public ble_maint::IPasswordHasher {
public:
    /// Writes what it saw in the given log, which must outlive the fake.
        // uses-cert: stamp GOLD CE53-C756-3989-6995
        explicit FakeHasher(HasherLog& log) : log_(log) {}

    /// Makes every later derive fail with the given error.
        // uses-cert: stamp GOLD F3BE-3091-46FF-2FB4
        void failWith(HashError error) { failure_ = error; }

        // uses-cert: stamp GOLD 012C-1159-113D-13AB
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
        // uses-cert: stamp GOLD 1ECD-1D8E-423A-67E8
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

}  // namespace ble_maint_test
