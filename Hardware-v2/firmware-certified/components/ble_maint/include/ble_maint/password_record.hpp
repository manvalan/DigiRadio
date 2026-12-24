// uses-cert: stamp-file GOLD 742B-84D6-388E-8885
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
#include "ble_maint/pbkdf2_iterations.hpp"

namespace ble_maint {

/// Reasons a stored SRP verifier record, or a verifier, is refused.
enum class RecordError {
    /// The size does not fit the format, or the declared verifier length
    /// does not match the bytes that are there.
    BadLength,
    /// The version byte is older than any this firmware reads.
    BadVersion,
    /// The CRC-32 does not match the bytes, or the stored iterations are out
    /// of range: the record is corrupt.
    BadChecksum,
    /// The version byte is higher than any this firmware knows: a newer
    /// firmware wrote the record. It is not corrupt.
    NewerVersion,
};

/// Salted hash of the maintenance password, used only to check the current
/// password when it is changed. It is PBKDF2-HMAC-SHA256 with a random salt.
// uses-cert: stamp GOLD 3159-5F41-1B44-0A36
struct PasswordHash {
    /// Random salt of the hash, never reused.
    std::array<std::uint8_t, kHashSaltBytes> salt;
    /// The hash of the password with that salt.
    std::array<std::uint8_t, kPasswordHashBytes> hash;
    /// Iterations the hash was derived with.
    Pbkdf2Iterations iterations;
};

/// What the board keeps of the maintenance password: the SRP salt and
/// verifier for the Bluetooth link, and the salted hash that checks the
/// current password. It is valid by construction: the salt has its exact size
/// and the verifier is never empty nor larger than kSrpVerifierMaxBytes.
// uses-cert: stamp GOLD 2ADF-5832-E270-820E
class PasswordRecord {
public:
    /// Reads a stored record of version 3 or 2, refusing it when its layout,
    /// CRC or iterations are wrong, or when its version is newer.
    static std::expected<PasswordRecord, RecordError> parse(
        std::span<const std::uint8_t> blob);

    /// Builds a record from a salt and a verifier of allowed length, and the
    /// hash of the same password.
    static std::expected<PasswordRecord, RecordError> make(
        std::span<const std::uint8_t, kSrpSaltBytes> salt,
        std::span<const std::uint8_t> verifier, const PasswordHash& hash);

    /// The exact bytes to store, always version 3: version, length, salt,
    /// verifier, hash salt, hash, iterations, CRC-32.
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
