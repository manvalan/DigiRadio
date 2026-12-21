// uses-cert: stamp-file GOLD C207-03E4-CB3E-4DE9
/// @file
/// Host tests of the SRP verifier record: format, limits and corruption.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <ranges>
#include <vector>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/crc32.hpp"
#include "ble_maint/srp_verifier_record.hpp"
#include "srp_record_test_constants.hpp"

namespace {

using ble_maint::RecordError;
using ble_maint::SrpVerifierRecord;
using Blob = std::vector<std::uint8_t>;
using Salt = std::array<std::uint8_t, ble_maint::kSrpSaltBytes>;

/// Offset of the first byte of the declared verifier length.
constexpr std::size_t kLengthOffset = ble_maint::kRecordVersionBytes;

/// Offset of the first salt byte in the blob.
constexpr std::size_t kSaltOffset = ble_maint::kRecordHeaderBytes;

/// Offset of the first verifier byte in the blob.
constexpr std::size_t kVerifierOffset =
    ble_maint::kRecordHeaderBytes + ble_maint::kSrpSaltBytes;

/// A salt with one repeated byte value.
// uses-cert: stamp GOLD DB1F-AB64-F9B7-7472
Salt filledSalt()
{
    Salt salt{};
    salt.fill(ble_maint_test::kSaltFill);
    return salt;
}

/// A verifier of the given length with one repeated byte value.
// uses-cert: stamp GOLD A31B-1B66-A394-43B3
Blob verifierOfLength(std::size_t length)
{
    return Blob(length, ble_maint_test::kVerifierFill);
}

/// The serialized record of a verifier of the given length.
// uses-cert: stamp GOLD D11B-1220-6D4E-B4BB
Blob blobWithVerifier(std::size_t length)
{
    return SrpVerifierRecord::make(filledSalt(), verifierOfLength(length))
        .value()
        .serialize();
}

/// Writes the value in little-endian order over width bytes from offset.
// uses-cert: stamp GOLD 8B34-98E5-E273-8B02
void storeLittleEndian(Blob& bytes, std::size_t offset, std::uint32_t value,
                       std::size_t width)
{
    for (std::size_t index = 0; index < width; ++index) {
        bytes.at(offset + index) = static_cast<std::uint8_t>(
            value >> (index * ble_maint::kByteBits));
    }
}

/// The body with its checksum appended, so that only the body can be at fault.
// uses-cert: stamp GOLD F4E2-0841-41C3-2F15
Blob sealed(Blob body)
{
    const std::uint32_t checksum = ble_maint::crc32(body);
    body.resize(body.size() + ble_maint::kRecordChecksumBytes);
    storeLittleEndian(body, body.size() - ble_maint::kRecordChecksumBytes,
                      checksum, ble_maint::kRecordChecksumBytes);
    return body;
}

/// Everything of the blob but its checksum.
// uses-cert: stamp GOLD 3341-0006-69BF-25C4
Blob bodyOf(const Blob& blob)
{
    const auto checksumStart =
        blob.end() - static_cast<std::ptrdiff_t>(
                         ble_maint::kRecordChecksumBytes);
    return Blob(blob.begin(), checksumStart);
}

/// The blob with its version byte replaced and its checksum made valid.
// uses-cert: stamp GOLD 9CAC-77EA-883D-08E2
Blob withVersion(const Blob& blob, std::uint8_t version)
{
    Blob body = bodyOf(blob);
    body.front() = version;
    return sealed(body);
}

/// The blob with its declared verifier length replaced and sealed.
// uses-cert: stamp GOLD DF49-5B35-90AE-FEE2
Blob withDeclaredLength(const Blob& blob, std::uint32_t length)
{
    Blob body = bodyOf(blob);
    storeLittleEndian(body, kLengthOffset, length,
                      ble_maint::kRecordLengthBytes);
    return sealed(body);
}

/// The blob with one bit inverted in the byte at the index.
// uses-cert: stamp GOLD 4979-898A-E950-113D
Blob withBitFlipped(Blob blob, std::size_t index)
{
    blob.at(index) ^= ble_maint_test::kFlipMask;
    return blob;
}

/// The reason the blob is refused, or nothing when it is parsed.
// uses-cert: stamp GOLD 3C5D-F0EB-CAA2-8E29
std::optional<RecordError> parseRefusal(const Blob& blob)
{
    const auto parsed = SrpVerifierRecord::parse(blob);
    if (parsed) {
        return std::nullopt;
    }
    return parsed.error();
}

/// The reason the verifier is refused by make(), or nothing when accepted.
// uses-cert: stamp GOLD D041-9917-B320-576D
std::optional<RecordError> makeRefusal(const Blob& verifier)
{
    const auto made = SrpVerifierRecord::make(filledSalt(), verifier);
    if (made) {
        return std::nullopt;
    }
    return made.error();
}

/// Makes a record of the verifier length, serializes and parses it back.
// uses-cert: stamp GOLD 4190-A9BE-6FC0-3E40
void expectRoundTrip(std::size_t verifierLength)
{
    const Blob verifier = verifierOfLength(verifierLength);
    const auto made = SrpVerifierRecord::make(filledSalt(), verifier);
    ASSERT_TRUE(made.has_value());
    const auto parsed = SrpVerifierRecord::parse(made->serialize());
    ASSERT_TRUE(parsed.has_value());
    EXPECT_TRUE(std::ranges::equal(parsed->salt(), filledSalt()));
    EXPECT_TRUE(std::ranges::equal(parsed->verifier(), verifier));
}

/// A record whose header declares declaredLength while its body carries
/// verifierBytes of verifier. The body is sized by the format and sealed with
/// a valid checksum, so only the declared length can be at fault.
// uses-cert: stamp GOLD 3344-22D1-D46E-3AB2
Blob recordDeclaring(std::uint32_t declaredLength, std::size_t verifierBytes)
{
    Blob body(ble_maint::kRecordHeaderBytes, 0);
    body.front() = ble_maint::kRecordVersion;
    storeLittleEndian(body, kLengthOffset, declaredLength,
                      ble_maint::kRecordLengthBytes);
    const Salt salt = filledSalt();
    body.insert(body.end(), salt.begin(), salt.end());
    const Blob verifier = verifierOfLength(verifierBytes);
    body.insert(body.end(), verifier.begin(), verifier.end());
    return sealed(body);
}

/// Size of a record with the given verifier length, by the format.
// uses-cert: stamp GOLD B1DB-CD6B-DC2F-C599
std::size_t expectedBlobBytes(std::size_t verifierLength)
{
    return ble_maint::kRecordHeaderBytes + ble_maint::kSrpSaltBytes +
           verifierLength + ble_maint::kRecordChecksumBytes;
}

}  // namespace

// uses-cert: stamp GOLD AC43-FC85-214C-AF8E
TEST(SrpVerifierRecord, ValidRecordIsAccepted)
{
    EXPECT_FALSE(parseRefusal(blobWithVerifier(ble_maint::kSrpSaltBytes))
                     .has_value());
}

// uses-cert: stamp GOLD 4948-BA80-C0BF-8AAE
TEST(SrpVerifierRecord, MaximalVerifierRoundTrips)
{
    expectRoundTrip(ble_maint::kSrpVerifierMaxBytes);
}

// uses-cert: stamp GOLD B4BD-2250-8CA4-93FA
TEST(SrpVerifierRecord, OneByteShortVerifierRoundTrips)
{
    expectRoundTrip(ble_maint::kSrpVerifierMaxBytes - 1);
}

// uses-cert: stamp GOLD D005-191F-0E35-9D0C
TEST(SrpVerifierRecord, SerializedBlobHasExactLength)
{
    EXPECT_EQ(blobWithVerifier(ble_maint::kSrpVerifierMaxBytes - 1).size(),
              expectedBlobBytes(ble_maint::kSrpVerifierMaxBytes - 1));
}

// uses-cert: stamp GOLD 7C6A-0BDE-98C8-82FF
TEST(SrpVerifierRecord, EmptyVerifierIsRefused)
{
    EXPECT_EQ(makeRefusal(verifierOfLength(0)), RecordError::BadLength);
}

// uses-cert: stamp GOLD 111B-5A3E-89A9-211F
TEST(SrpVerifierRecord, VerifierOneByteAboveMaximumIsRefused)
{
    EXPECT_EQ(makeRefusal(verifierOfLength(
                  ble_maint::kSrpVerifierMaxBytes + 1)),
              RecordError::BadLength);
}

// uses-cert: stamp GOLD B67B-E8AC-6614-173C
TEST(SrpVerifierRecord, TruncatedBlobIsBadLength)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpVerifierMaxBytes);
    blob.pop_back();
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD B1D5-8C4A-3E33-EEAF
TEST(SrpVerifierRecord, ExtendedBlobIsBadLength)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpVerifierMaxBytes);
    blob.push_back(ble_maint_test::kVerifierFill);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD 3609-2B2A-8FA8-6CFA
TEST(SrpVerifierRecord, BlobShorterThanTheMinimumIsBadLength)
{
    const Blob blob(ble_maint::kRecordMinimumBytes - 1, 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD C5A2-EDAC-3B60-7EC9
TEST(SrpVerifierRecord, DeclaredLengthOfZeroIsBadLength)
{
    const Blob blob =
        withDeclaredLength(blobWithVerifier(ble_maint::kSrpSaltBytes), 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

/// Declared length of zero, with a body sized and sealed to match it.
// uses-cert: stamp GOLD 69E8-FBF1-BCBB-6CB8
TEST(SrpVerifierRecord, SealedRecordDeclaringZeroIsBadLength)
{
    EXPECT_EQ(parseRefusal(recordDeclaring(0, 0)), RecordError::BadLength);
}

/// Declared length one above the maximum, with a body sized and sealed to
/// match it, so that only the range check can refuse the record.
// uses-cert: stamp GOLD 9FFC-AA26-4E5D-E588
TEST(SrpVerifierRecord, SealedRecordDeclaringAboveMaximumIsBadLength)
{
    const std::size_t aboveMaximum = ble_maint::kSrpVerifierMaxBytes + 1;
    EXPECT_EQ(parseRefusal(recordDeclaring(aboveMaximum, aboveMaximum)),
              RecordError::BadLength);
}

// uses-cert: stamp GOLD 6EEC-A906-1A30-D3C9
TEST(SrpVerifierRecord, DeclaredLengthAboveMaximumIsBadLength)
{
    const Blob blob = withDeclaredLength(
        blobWithVerifier(ble_maint::kSrpSaltBytes),
        ble_maint::kSrpVerifierMaxBytes + 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD DFEE-614C-81D8-8EE9
TEST(SrpVerifierRecord, VersionZeroIsBadVersion)
{
    const Blob blob =
        withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes), 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadVersion);
}

// uses-cert: stamp GOLD 8EF4-1D1F-AB36-232D
TEST(SrpVerifierRecord, VersionTwoIsBadVersion)
{
    const Blob blob =
        withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes), 2);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadVersion);
}

// uses-cert: stamp GOLD 7EF7-5A2E-0108-62CE
TEST(SrpVerifierRecord, BitFlipInSaltIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes), kSaltOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD 5EC2-62E3-A9EB-6A6D
TEST(SrpVerifierRecord, BitFlipInVerifierIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes), kVerifierOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD FC84-E5C5-3CEF-309A
TEST(SrpVerifierRecord, BitFlipInChecksumIsBadChecksum)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpSaltBytes);
    const std::size_t checksumOffset = blob.size() -
                                       ble_maint::kRecordChecksumBytes;
    blob = withBitFlipped(blob, checksumOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}
