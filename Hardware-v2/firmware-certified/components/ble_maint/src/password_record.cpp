// uses-cert: stamp-file GOLD 5026-7AAE-559D-AA96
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
#include "core/little_endian.hpp"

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

/// Bytes of the iterations field in a record of the version.
// uses-cert: stamp GOLD C6A1-F6BC-C447-9FE4
std::size_t iterationsBytesOf(std::uint8_t version)
{
    return version == kLegacyRecordVersion ? 0 : kRecordIterationsBytes;
}

/// Number of bytes of a record of the version whose verifier has the given
/// length.
// uses-cert: stamp GOLD 4062-36A3-07F2-C380
std::size_t recordBytesFor(std::uint8_t version, std::size_t verifierLength)
{
    return kRecordHeaderBytes + kSrpSaltBytes + verifierLength +
           kRecordHashBytes + iterationsBytesOf(version) +
           kRecordChecksumBytes;
}

/// The verifier length the record declares in its header.
// uses-cert: stamp GOLD 3A2D-626C-89D1-0567
std::size_t declaredLengthOf(std::span<const std::uint8_t> blob)
{
    return readLittleEndian(
        blob.subspan(kRecordVersionBytes, kRecordLengthBytes));
}

/// Refuses a declared length that is out of range or not the blob size.
// uses-cert: stamp GOLD C15D-3FE7-32B7-A8E7
std::expected<void, RecordError> checkDeclaredLength(
    std::span<const std::uint8_t> blob)
{
    const std::size_t declared = declaredLengthOf(blob);
    if (declared == 0 || declared > kSrpVerifierMaxBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    if (blob.size() != recordBytesFor(blob[0], declared)) {
        return std::unexpected(RecordError::BadLength);
    }
    return {};
}

/// Refuses the version of a newer firmware before anything else is read: its
/// layout is not known here.
// uses-cert: stamp GOLD 182D-D5C7-DF8D-85CE
std::expected<void, RecordError> checkNotNewer(
    std::span<const std::uint8_t> blob)
{
    if (!blob.empty() && blob[0] > kRecordVersion) {
        return std::unexpected(RecordError::NewerVersion);
    }
    return {};
}

/// Checks the size, the version and the declared length, in that order.
// uses-cert: stamp GOLD DAF3-FC90-580E-F28E
std::expected<void, RecordError> checkLayout(
    std::span<const std::uint8_t> blob)
{
    if (blob.size() < kRecordMinimumBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    if (blob[0] != kLegacyRecordVersion && blob[0] != kRecordVersion) {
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

/// Checks the version is not newer, the layout and then the CRC-32.
// uses-cert: stamp GOLD F597-8913-EEF1-7C07
std::expected<void, RecordError> checkIntegrity(
    std::span<const std::uint8_t> blob)
{
    const std::expected<void, RecordError> known = checkNotNewer(blob);
    if (!known) {
        return known;
    }
    const std::expected<void, RecordError> layout = checkLayout(blob);
    if (!layout) {
        return layout;
    }
    return checkChecksum(blob);
}

/// The iterations of an intact blob: stored before the CRC-32 from version 3,
/// fixed before it. A count out of range makes the record corrupt.
// uses-cert: stamp GOLD 8F32-C120-9254-21DE
std::expected<Pbkdf2Iterations, RecordError> iterationsOf(
    std::span<const std::uint8_t> blob)
{
    if (blob[0] == kLegacyRecordVersion) {
        return kLegacyRecordIterations;
    }
    const std::size_t offset =
        blob.size() - kRecordChecksumBytes - kRecordIterationsBytes;
    const auto iterations = Pbkdf2Iterations::make(
        core::Id<IterationsTag>{core::readU32Le(blob, offset)});
    if (!iterations) {
        return std::unexpected(RecordError::BadChecksum);
    }
    return *iterations;
}

/// The salt and the hash, read from the hash part of a blob, with the
/// iterations of the record.
// uses-cert: stamp GOLD DFC6-5B86-F5F2-69F4
PasswordHash hashAt(std::span<const std::uint8_t> part,
                    Pbkdf2Iterations iterations)
{
    PasswordHash hash{{}, {}, iterations};
    std::copy_n(part.begin(), kHashSaltBytes, hash.salt.begin());
    std::copy_n(part.begin() + kHashSaltBytes, kPasswordHashBytes,
                hash.hash.begin());
    return hash;
}

}  // namespace

// uses-cert: stamp GOLD 2A87-ACA9-4700-BB87
std::expected<PasswordRecord, RecordError> PasswordRecord::parse(
    std::span<const std::uint8_t> blob)
{
    const std::expected<void, RecordError> intact = checkIntegrity(blob);
    if (!intact) {
        return std::unexpected(intact.error());
    }
    const auto iterations = iterationsOf(blob);
    if (!iterations) {
        return std::unexpected(iterations.error());
    }
    const std::size_t verifierLength = declaredLengthOf(blob);
    return PasswordRecord(
        blob.subspan<kRecordHeaderBytes, kSrpSaltBytes>(),
        blob.subspan(kRecordHeaderBytes + kSrpSaltBytes, verifierLength),
        hashAt(blob.subspan(kRecordHeaderBytes + kSrpSaltBytes +
                                verifierLength,
                            kRecordHashBytes),
               *iterations));
}

// uses-cert: stamp GOLD DB98-32C0-2DF2-3912
std::expected<PasswordRecord, RecordError> PasswordRecord::make(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier, const PasswordHash& hash)
{
    if (verifier.empty() || verifier.size() > kSrpVerifierMaxBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    return PasswordRecord(salt, verifier, hash);
}

// uses-cert: stamp GOLD 003D-7F8C-3764-5936
std::vector<std::uint8_t> PasswordRecord::serialize() const
{
    std::vector<std::uint8_t> blob;
    blob.reserve(recordBytesFor(kRecordVersion, verifierLength_));
    blob.push_back(kRecordVersion);
    appendLittleEndian(blob, static_cast<std::uint32_t>(verifierLength_),
                       kRecordLengthBytes);
    blob.insert(blob.end(), salt_.begin(), salt_.end());
    const std::span<const std::uint8_t> verifierBytes = verifier();
    blob.insert(blob.end(), verifierBytes.begin(), verifierBytes.end());
    blob.insert(blob.end(), hash_.salt.begin(), hash_.salt.end());
    blob.insert(blob.end(), hash_.hash.begin(), hash_.hash.end());
    core::appendU32Le(blob, hash_.iterations.value().value());
    appendLittleEndian(blob, crc32(blob), kRecordChecksumBytes);
    return blob;
}

// uses-cert: stamp GOLD 4D85-544A-EF4E-19F5
std::span<const std::uint8_t> PasswordRecord::salt() const
{
    return std::span<const std::uint8_t>(salt_);
}

// uses-cert: stamp GOLD 6102-90AE-FDB0-4A75
std::span<const std::uint8_t> PasswordRecord::verifier() const
{
    return std::span<const std::uint8_t>(verifier_).first(verifierLength_);
}

// uses-cert: stamp GOLD 1274-AA17-58BF-8A93
PasswordRecord::PasswordRecord(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier, const PasswordHash& hash)
    : salt_{}, verifier_{}, verifierLength_(verifier.size()), hash_(hash)
{
    std::copy(salt.begin(), salt.end(), salt_.begin());
    std::copy(verifier.begin(), verifier.end(), verifier_.begin());
}

// uses-cert: stamp GOLD E461-BE42-C44B-A891
const PasswordHash& PasswordRecord::hash() const
{
    return hash_;
}

}  // namespace ble_maint
