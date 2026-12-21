// uses-cert: stamp-file GOLD F611-D7D0-808F-439F
/// @file
/// Record of the maintenance password: the SRP salt and verifier, stored as
/// one record.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

/// Reasons a stored SRP verifier record, or a verifier, is refused.
enum class RecordError {
    /// The size does not fit the format, or the declared verifier length
    /// does not match the bytes that are there.
    BadLength,
    /// The version byte is not the one this firmware writes.
    BadVersion,
    /// The CRC-32 does not match the bytes: the record is corrupt.
    BadChecksum,
};

/// Salted hash of the maintenance password, used only to check the current
/// password when it is changed. It is PBKDF2-HMAC-SHA256 with a random salt.
// uses-cert: stamp GOLD 4A7C-765B-0BB1-0E1C
struct PasswordHash {
    /// Random salt of the hash, never reused.
    std::array<std::uint8_t, kHashSaltBytes> salt;
    /// The hash of the password with that salt.
    std::array<std::uint8_t, kPasswordHashBytes> hash;
};

/// What the board keeps of the maintenance password: the SRP salt and
/// verifier for the Bluetooth link, and the salted hash that checks the
/// current password. It is valid by construction: the salt has its exact size
/// and the verifier is never empty nor larger than kSrpVerifierMaxBytes.
// uses-cert: stamp GOLD 7A55-54A5-9B21-0239
class PasswordRecord {
public:
    /// Reads a stored record, refusing it when its layout or CRC is wrong.
    static std::expected<PasswordRecord, RecordError> parse(
        std::span<const std::uint8_t> blob);

    /// Builds a record from a salt and a verifier of allowed length, and the
    /// hash of the same password.
    static std::expected<PasswordRecord, RecordError> make(
        std::span<const std::uint8_t, kSrpSaltBytes> salt,
        std::span<const std::uint8_t> verifier, const PasswordHash& hash);

    /// The exact bytes to store: version, length, salt, verifier, hash salt,
    /// hash, CRC-32.
    std::vector<std::uint8_t> serialize() const;

    /// The salt, always kSrpSaltBytes long.
    std::span<const std::uint8_t> salt() const;

    /// The verifier, as long as the record declared it.
    std::span<const std::uint8_t> verifier() const;

    /// The salted hash of the password.
    const PasswordHash& hash() const;

private:
    PasswordRecord(std::span<const std::uint8_t, kSrpSaltBytes> salt,
                   std::span<const std::uint8_t> verifier,
                   const PasswordHash& hash);

    std::array<std::uint8_t, kSrpSaltBytes> salt_;
    std::array<std::uint8_t, kSrpVerifierMaxBytes> verifier_;
    std::size_t verifierLength_;
    PasswordHash hash_;
};

}  // namespace ble_maint
