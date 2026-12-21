// uses-cert: stamp-file GOLD 3E76-3535-CB0E-AD5A
/// @file
/// SRP salt and verifier of the maintenance password, stored as one record.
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
// uses-cert: stamp GOLD 9C73-E254-B6CD-5247
class SrpVerifierRecord {
public:
    /// Reads a stored record, refusing it when its layout or CRC is wrong.
    static std::expected<SrpVerifierRecord, RecordError> parse(
        std::span<const std::uint8_t> blob);

    /// Builds a record from a salt and a verifier of allowed length.
    static std::expected<SrpVerifierRecord, RecordError> make(
        std::span<const std::uint8_t, kSrpSaltBytes> salt,
        std::span<const std::uint8_t> verifier);

    /// The exact bytes to store: version, length, salt, verifier, CRC-32.
    std::vector<std::uint8_t> serialize() const;

    /// The salt, always kSrpSaltBytes long.
    std::span<const std::uint8_t> salt() const;

    /// The verifier, as long as the record declared it.
    std::span<const std::uint8_t> verifier() const;

private:
    SrpVerifierRecord(std::span<const std::uint8_t, kSrpSaltBytes> salt,
                      std::span<const std::uint8_t> verifier);

    std::array<std::uint8_t, kSrpSaltBytes> salt_;
    std::array<std::uint8_t, kSrpVerifierMaxBytes> verifier_;
    std::size_t verifierLength_;
};

}  // namespace ble_maint
