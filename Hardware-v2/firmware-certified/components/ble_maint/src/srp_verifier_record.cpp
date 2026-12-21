// uses-cert: stamp-file GOLD CD6C-B238-C134-97A3
/// @file
/// SRP verifier record implementation: layout checked first, CRC-32 after.
#include "ble_maint/srp_verifier_record.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/crc32.hpp"

namespace ble_maint {

namespace {

/// Reads the bytes as one little-endian number; the first byte is the lowest.
// uses-cert: stamp GOLD EB71-225D-9EC3-B950
std::uint32_t readLittleEndian(std::span<const std::uint8_t> bytes)
{
    std::uint32_t value = 0;
    for (std::size_t index = 0; index < bytes.size(); ++index) {
        value |= static_cast<std::uint32_t>(bytes[index])
                 << (index * kByteBits);
    }
    return value;
}

/// Appends the value as width little-endian bytes.
// uses-cert: stamp GOLD 5359-92F3-2A90-5CD9
void appendLittleEndian(std::vector<std::uint8_t>& out, std::uint32_t value,
                        std::size_t width)
{
    for (std::size_t index = 0; index < width; ++index) {
        out.push_back(static_cast<std::uint8_t>(value >> (index * kByteBits)));
    }
}

/// Number of bytes of a record whose verifier has the given length.
// uses-cert: stamp GOLD E728-0ECA-C9C6-2360
std::size_t recordBytesFor(std::size_t verifierLength)
{
    return kRecordHeaderBytes + kSrpSaltBytes + verifierLength +
           kRecordChecksumBytes;
}

/// The verifier length the record declares in its header.
// uses-cert: stamp GOLD 070E-D9A4-0D9D-B884
std::size_t declaredLengthOf(std::span<const std::uint8_t> blob)
{
    return readLittleEndian(
        blob.subspan(kRecordVersionBytes, kRecordLengthBytes));
}

/// Refuses a declared length that is out of range or not the blob size.
// uses-cert: stamp GOLD 7F2F-56AC-FD03-3E58
std::expected<void, RecordError> checkDeclaredLength(
    std::span<const std::uint8_t> blob)
{
    const std::size_t declared = declaredLengthOf(blob);
    if (declared == 0 || declared > kSrpVerifierMaxBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    if (blob.size() != recordBytesFor(declared)) {
        return std::unexpected(RecordError::BadLength);
    }
    return {};
}

/// Checks the size, the version and the declared length, in that order.
// uses-cert: stamp GOLD 4668-A9A3-F4CF-042B
std::expected<void, RecordError> checkLayout(
    std::span<const std::uint8_t> blob)
{
    if (blob.size() < kRecordMinimumBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    if (blob[0] != kRecordVersion) {
        return std::unexpected(RecordError::BadVersion);
    }
    return checkDeclaredLength(blob);
}

/// Checks that the CRC-32 stored at the end matches the rest of the blob.
// uses-cert: stamp GOLD ACFC-C7AC-E034-8735
std::expected<void, RecordError> checkChecksum(
    std::span<const std::uint8_t> blob)
{
    const std::size_t bodySize = blob.size() - kRecordChecksumBytes;
    const std::uint32_t stored =
        readLittleEndian(blob.subspan(bodySize, kRecordChecksumBytes));
    if (crc32(blob.first(bodySize)) != stored) {
        return std::unexpected(RecordError::BadChecksum);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 7D17-C68F-CC4F-CBC6
std::expected<SrpVerifierRecord, RecordError> SrpVerifierRecord::parse(
    std::span<const std::uint8_t> blob)
{
    const std::expected<void, RecordError> layout = checkLayout(blob);
    if (!layout) {
        return std::unexpected(layout.error());
    }
    const std::expected<void, RecordError> checksum = checkChecksum(blob);
    if (!checksum) {
        return std::unexpected(checksum.error());
    }
    return SrpVerifierRecord(
        blob.subspan<kRecordHeaderBytes, kSrpSaltBytes>(),
        blob.subspan(kRecordHeaderBytes + kSrpSaltBytes,
                     declaredLengthOf(blob)));
}

// uses-cert: stamp GOLD E2C7-E7D1-5C39-B92D
std::expected<SrpVerifierRecord, RecordError> SrpVerifierRecord::make(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier)
{
    if (verifier.empty() || verifier.size() > kSrpVerifierMaxBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    return SrpVerifierRecord(salt, verifier);
}

// uses-cert: stamp GOLD 2BE4-22AF-D9EE-7E5C
std::vector<std::uint8_t> SrpVerifierRecord::serialize() const
{
    std::vector<std::uint8_t> blob;
    blob.reserve(recordBytesFor(verifierLength_));
    blob.push_back(kRecordVersion);
    appendLittleEndian(blob, static_cast<std::uint32_t>(verifierLength_),
                       kRecordLengthBytes);
    blob.insert(blob.end(), salt_.begin(), salt_.end());
    const std::span<const std::uint8_t> verifierBytes = verifier();
    blob.insert(blob.end(), verifierBytes.begin(), verifierBytes.end());
    appendLittleEndian(blob, crc32(blob), kRecordChecksumBytes);
    return blob;
}

// uses-cert: stamp GOLD CA13-152F-1B2E-203A
std::span<const std::uint8_t> SrpVerifierRecord::salt() const
{
    return std::span<const std::uint8_t>(salt_);
}

// uses-cert: stamp GOLD EBE1-F1E0-2576-1DF1
std::span<const std::uint8_t> SrpVerifierRecord::verifier() const
{
    return std::span<const std::uint8_t>(verifier_).first(verifierLength_);
}

// uses-cert: stamp GOLD D10A-E5C8-FF3F-6290
SrpVerifierRecord::SrpVerifierRecord(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier)
    : salt_{}, verifier_{}, verifierLength_(verifier.size())
{
    std::copy(salt.begin(), salt.end(), salt_.begin());
    std::copy(verifier.begin(), verifier.end(), verifier_.begin());
}

}  // namespace ble_maint
