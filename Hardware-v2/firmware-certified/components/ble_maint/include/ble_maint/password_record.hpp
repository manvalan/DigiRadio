// uses-cert: stamp-file GOLD 762A-0256-32A7-8C34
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

/// Salt and verifier of the maintenance password. It is valid by
/// construction: the salt has its exact size and the verifier is never empty
/// nor larger than kSrpVerifierMaxBytes.
// uses-cert: stamp GOLD 0E82-58F5-2D99-047E
class PasswordRecord {
public:
    /// Reads a stored record, refusing it when its layout or CRC is wrong.
    static std::expected<PasswordRecord, RecordError> parse(
        std::span<const std::uint8_t> blob);

    /// Builds a record from a salt and a verifier of allowed length.
    static std::expected<PasswordRecord, RecordError> make(
        std::span<const std::uint8_t, kSrpSaltBytes> salt,
        std::span<const std::uint8_t> verifier);

    /// The exact bytes to store: version, length, salt, verifier, CRC-32.
    std::vector<std::uint8_t> serialize() const;

    /// The salt, always kSrpSaltBytes long.
    std::span<const std::uint8_t> salt() const;

    /// The verifier, as long as the record declared it.
    std::span<const std::uint8_t> verifier() const;

private:
    PasswordRecord(std::span<const std::uint8_t, kSrpSaltBytes> salt,
                      std::span<const std::uint8_t> verifier);

    std::array<std::uint8_t, kSrpSaltBytes> salt_;
    std::array<std::uint8_t, kSrpVerifierMaxBytes> verifier_;
    std::size_t verifierLength_;
};

}  // namespace ble_maint
