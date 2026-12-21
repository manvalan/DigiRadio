// uses-cert: stamp-file GOLD 50FA-6A3C-441A-A6FB
/// @file
/// SRP verifier record implementation: layout checked first, CRC-32 after.
#include "ble_maint/password_record.hpp"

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
// uses-cert: stamp GOLD 1135-9CE8-A00B-1ADF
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
// uses-cert: stamp GOLD 5709-E0F3-81F7-51AF
void appendLittleEndian(std::vector<std::uint8_t>& out, std::uint32_t value,
                        std::size_t width)
{
    for (std::size_t index = 0; index < width; ++index) {
        out.push_back(static_cast<std::uint8_t>(value >> (index * kByteBits)));
    }
}

/// Number of bytes of a record whose verifier has the given length.
// uses-cert: stamp GOLD 963F-D8DD-12CD-C956
std::size_t recordBytesFor(std::size_t verifierLength)
{
    return kRecordHeaderBytes + kSrpSaltBytes + verifierLength +
           kRecordHashBytes + kRecordChecksumBytes;
}

/// The verifier length the record declares in its header.
// uses-cert: stamp GOLD 3A2D-626C-89D1-0567
std::size_t declaredLengthOf(std::span<const std::uint8_t> blob)
{
    return readLittleEndian(
        blob.subspan(kRecordVersionBytes, kRecordLengthBytes));
}

/// Refuses a declared length that is out of range or not the blob size.
// uses-cert: stamp GOLD DB45-65C5-F66F-7187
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
// uses-cert: stamp GOLD B9C3-CE43-23D8-D064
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
// uses-cert: stamp GOLD 3C9A-E8A9-2FFE-EC4F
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

/// The salt and the hash, read from the hash part of a blob.
// uses-cert: stamp GOLD 1D1E-2716-A705-0DFA
PasswordHash hashAt(std::span<const std::uint8_t> part)
{
    PasswordHash hash{};
    std::copy_n(part.begin(), kHashSaltBytes, hash.salt.begin());
    std::copy_n(part.begin() + kHashSaltBytes, kPasswordHashBytes,
                hash.hash.begin());
    return hash;
}

}  // namespace

// uses-cert: stamp GOLD EFAB-9D1A-2207-20A7
std::expected<PasswordRecord, RecordError> PasswordRecord::parse(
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
    const std::size_t verifierLength = declaredLengthOf(blob);
    return PasswordRecord(
        blob.subspan<kRecordHeaderBytes, kSrpSaltBytes>(),
        blob.subspan(kRecordHeaderBytes + kSrpSaltBytes, verifierLength),
        hashAt(blob.subspan(kRecordHeaderBytes + kSrpSaltBytes +
                                verifierLength,
                            kRecordHashBytes)));
}

// uses-cert: stamp GOLD 6182-B145-4225-D9D2
std::expected<PasswordRecord, RecordError> PasswordRecord::make(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier, const PasswordHash& hash)
{
    if (verifier.empty() || verifier.size() > kSrpVerifierMaxBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    return PasswordRecord(salt, verifier, hash);
}

// uses-cert: stamp GOLD FEDB-8E41-DA93-541B
std::vector<std::uint8_t> PasswordRecord::serialize() const
{
    std::vector<std::uint8_t> blob;
    blob.reserve(recordBytesFor(verifierLength_));
    blob.push_back(kRecordVersion);
    appendLittleEndian(blob, static_cast<std::uint32_t>(verifierLength_),
                       kRecordLengthBytes);
    blob.insert(blob.end(), salt_.begin(), salt_.end());
    const std::span<const std::uint8_t> verifierBytes = verifier();
    blob.insert(blob.end(), verifierBytes.begin(), verifierBytes.end());
    blob.insert(blob.end(), hash_.salt.begin(), hash_.salt.end());
    blob.insert(blob.end(), hash_.hash.begin(), hash_.hash.end());
    appendLittleEndian(blob, crc32(blob), kRecordChecksumBytes);
    return blob;
}

// uses-cert: stamp GOLD 0A9D-F346-787A-D1F1
std::span<const std::uint8_t> PasswordRecord::salt() const
{
    return std::span<const std::uint8_t>(salt_);
}

// uses-cert: stamp GOLD 40B0-8625-5362-ECEE
std::span<const std::uint8_t> PasswordRecord::verifier() const
{
    return std::span<const std::uint8_t>(verifier_).first(verifierLength_);
}

// uses-cert: stamp GOLD 6F4D-E868-67F7-9FE5
PasswordRecord::PasswordRecord(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier, const PasswordHash& hash)
    : salt_{}, verifier_{}, verifierLength_(verifier.size()), hash_(hash)
{
    std::copy(salt.begin(), salt.end(), salt_.begin());
    std::copy(verifier.begin(), verifier.end(), verifier_.begin());
}

// uses-cert: stamp GOLD D05E-5EAA-D714-D967
const PasswordHash& PasswordRecord::hash() const
{
    return hash_;
}

}  // namespace ble_maint
