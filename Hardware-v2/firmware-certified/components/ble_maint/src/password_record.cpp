// uses-cert: stamp-file GOLD D2C0-5B77-08A5-1122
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
// uses-cert: stamp GOLD 92A8-39D9-367D-1F43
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
// uses-cert: stamp GOLD BED0-53CB-CE30-1A3C
void appendLittleEndian(std::vector<std::uint8_t>& out, std::uint32_t value,
                        std::size_t width)
{
    for (std::size_t index = 0; index < width; ++index) {
        out.push_back(static_cast<std::uint8_t>(value >> (index * kByteBits)));
    }
}

/// Bytes of the iterations field in a record of the version.
// uses-cert: stamp GOLD A68E-AC2D-CDF0-9384
std::size_t iterationsBytesOf(std::uint8_t version)
{
    return version == kLegacyRecordVersion ? 0 : kRecordIterationsBytes;
}

/// Number of bytes of a record of the version whose verifier has the given
/// length.
// uses-cert: stamp GOLD EF76-B845-D486-2EC8
std::size_t recordBytesFor(std::uint8_t version, std::size_t verifierLength)
{
    return kRecordHeaderBytes + kSrpSaltBytes + verifierLength +
           kRecordHashBytes + iterationsBytesOf(version) +
           kRecordChecksumBytes;
}

/// The verifier length the record declares in its header.
// uses-cert: stamp GOLD B95E-5928-9E50-A495
std::size_t declaredLengthOf(std::span<const std::uint8_t> blob)
{
    return readLittleEndian(
        blob.subspan(kRecordVersionBytes, kRecordLengthBytes));
}

/// Refuses a declared length that is out of range or not the blob size.
// uses-cert: stamp GOLD 3B59-6DBE-B80E-B454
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
// uses-cert: stamp GOLD B18A-9478-4F8F-690C
std::expected<void, RecordError> checkNotNewer(
    std::span<const std::uint8_t> blob)
{
    if (!blob.empty() && blob[0] > kRecordVersion) {
        return std::unexpected(RecordError::NewerVersion);
    }
    return {};
}

/// Checks the size, the version and the declared length, in that order.
// uses-cert: stamp GOLD FC63-EF6E-00B8-ED26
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
// uses-cert: stamp GOLD 7995-A80F-A398-50A6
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
// uses-cert: stamp GOLD 918E-D855-D225-F559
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
// uses-cert: stamp GOLD 9633-DCEC-EB22-73AD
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
// uses-cert: stamp GOLD 5F2E-FBEA-9407-CAD9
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

// uses-cert: stamp GOLD 8B29-9B75-83B6-0D4C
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

// uses-cert: stamp GOLD 6CC0-C37F-8FBC-3F64
std::expected<PasswordRecord, RecordError> PasswordRecord::make(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier, const PasswordHash& hash)
{
    if (verifier.empty() || verifier.size() > kSrpVerifierMaxBytes) {
        return std::unexpected(RecordError::BadLength);
    }
    return PasswordRecord(salt, verifier, hash);
}

// uses-cert: stamp GOLD 9946-1B62-A08C-B9F1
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

// uses-cert: stamp GOLD 592A-D0F3-83B4-71BC
std::span<const std::uint8_t> PasswordRecord::salt() const
{
    return std::span<const std::uint8_t>(salt_);
}

// uses-cert: stamp GOLD 6004-9D8D-6D4A-AA0C
std::span<const std::uint8_t> PasswordRecord::verifier() const
{
    return std::span<const std::uint8_t>(verifier_).first(verifierLength_);
}

// uses-cert: stamp GOLD DA50-4C65-6973-BE54
PasswordRecord::PasswordRecord(
    std::span<const std::uint8_t, kSrpSaltBytes> salt,
    std::span<const std::uint8_t> verifier, const PasswordHash& hash)
    : salt_{}, verifier_{}, verifierLength_(verifier.size()), hash_(hash)
{
    std::copy(salt.begin(), salt.end(), salt_.begin());
    std::copy(verifier.begin(), verifier.end(), verifier_.begin());
}

// uses-cert: stamp GOLD 3A21-8A18-C253-7F23
const PasswordHash& PasswordRecord::hash() const
{
    return hash_;
}

}  // namespace ble_maint
