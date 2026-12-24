// uses-cert: stamp-file GOLD 6A0F-8B1C-8D11-3132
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
#include "ble_maint/password_record.hpp"
#include "iteration_test_constants.hpp"
#include "srp_record_test_constants.hpp"

namespace {

using ble_maint::RecordError;
using ble_maint::PasswordRecord;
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
// uses-cert: stamp GOLD 96DA-D84B-D447-43A7
Salt filledSalt()
{
    Salt salt{};
    salt.fill(ble_maint_test::kSaltFill);
    return salt;
}

/// The hash that checks the current password, with repeated byte values.
// uses-cert: stamp GOLD E48A-EFCC-984A-EF3A
ble_maint::PasswordHash filledHash()
{
    ble_maint::PasswordHash hash{{}, {},
                                 ble_maint::kDefaultPbkdf2Iterations};
    hash.salt.fill(ble_maint_test::kHashSaltFill);
    hash.hash.fill(ble_maint_test::kHashFill);
    return hash;
}

/// A verifier of the given length with one repeated byte value.
// uses-cert: stamp GOLD 5897-C9C3-064F-2872
Blob verifierOfLength(std::size_t length)
{
    return Blob(length, ble_maint_test::kVerifierFill);
}

/// The serialized record of a verifier of the given length.
// uses-cert: stamp GOLD C17B-FD45-7428-B7F3
Blob blobWithVerifier(std::size_t length)
{
    return PasswordRecord::make(filledSalt(), verifierOfLength(length),
                                filledHash())
        .value()
        .serialize();
}

/// Writes the value in little-endian order over width bytes from offset.
// uses-cert: stamp GOLD 6B9C-3AD7-B898-EE68
void storeLittleEndian(Blob& bytes, std::size_t offset, std::uint32_t value,
                       std::size_t width)
{
    for (std::size_t index = 0; index < width; ++index) {
        bytes.at(offset + index) = static_cast<std::uint8_t>(
            value >> (index * ble_maint::kByteBits));
    }
}

/// The body with its checksum appended, so that only the body can be at fault.
// uses-cert: stamp GOLD 5E41-A50C-9363-EC14
Blob sealed(Blob body)
{
    const std::uint32_t checksum = ble_maint::crc32(body);
    body.resize(body.size() + ble_maint::kRecordChecksumBytes);
    storeLittleEndian(body, body.size() - ble_maint::kRecordChecksumBytes,
                      checksum, ble_maint::kRecordChecksumBytes);
    return body;
}

/// Everything of the blob but its checksum.
// uses-cert: stamp GOLD C9CF-5E66-F52D-44A3
Blob bodyOf(const Blob& blob)
{
    const auto checksumStart =
        blob.end() - static_cast<std::ptrdiff_t>(
                         ble_maint::kRecordChecksumBytes);
    return Blob(blob.begin(), checksumStart);
}

/// The blob with its version byte replaced and its checksum made valid.
// uses-cert: stamp GOLD 6A40-388E-A4AC-3849
Blob withVersion(const Blob& blob, std::uint8_t version)
{
    Blob body = bodyOf(blob);
    body.front() = version;
    return sealed(body);
}

/// The blob with its declared verifier length replaced and sealed.
// uses-cert: stamp GOLD 0540-8CC7-CAC1-310B
Blob withDeclaredLength(const Blob& blob, std::uint32_t length)
{
    Blob body = bodyOf(blob);
    storeLittleEndian(body, kLengthOffset, length,
                      ble_maint::kRecordLengthBytes);
    return sealed(body);
}

/// The blob with one bit inverted in the byte at the index.
// uses-cert: stamp GOLD 55F5-6809-555A-566F
Blob withBitFlipped(Blob blob, std::size_t index)
{
    blob.at(index) ^= ble_maint_test::kFlipMask;
    return blob;
}

/// The reason the blob is refused, or nothing when it is parsed.
// uses-cert: stamp GOLD 057A-CF74-BED5-C014
std::optional<RecordError> parseRefusal(const Blob& blob)
{
    const auto parsed = PasswordRecord::parse(blob);
    if (parsed) {
        return std::nullopt;
    }
    return parsed.error();
}

/// The reason the verifier is refused by make(), or nothing when accepted.
// uses-cert: stamp GOLD FEE1-BF5F-A3B4-1821
std::optional<RecordError> makeRefusal(const Blob& verifier)
{
    const auto made =
        PasswordRecord::make(filledSalt(), verifier, filledHash());
    if (made) {
        return std::nullopt;
    }
    return made.error();
}

/// Makes a record of the verifier length, serializes and parses it back.
// uses-cert: stamp GOLD B912-FCCD-E9DF-432C
void expectRoundTrip(std::size_t verifierLength)
{
    const Blob verifier = verifierOfLength(verifierLength);
    const auto made =
        PasswordRecord::make(filledSalt(), verifier, filledHash());
    ASSERT_TRUE(made.has_value());
    const auto parsed = PasswordRecord::parse(made->serialize());
    ASSERT_TRUE(parsed.has_value());
    EXPECT_TRUE(std::ranges::equal(parsed->salt(), filledSalt()));
    EXPECT_TRUE(std::ranges::equal(parsed->verifier(), verifier));
    EXPECT_EQ(parsed->hash().salt, filledHash().salt);
    EXPECT_EQ(parsed->hash().hash, filledHash().hash);
}

/// A record whose header declares declaredLength while its body carries
/// verifierBytes of verifier. The body is sized by the format and sealed with
/// a valid checksum, so only the declared length can be at fault.
// uses-cert: stamp GOLD 45C0-E56C-F086-1925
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
    const ble_maint::PasswordHash hash = filledHash();
    body.insert(body.end(), hash.salt.begin(), hash.salt.end());
    body.insert(body.end(), hash.hash.begin(), hash.hash.end());
    body.resize(body.size() + ble_maint::kRecordIterationsBytes);
    storeLittleEndian(
        body, body.size() - ble_maint::kRecordIterationsBytes,
        hash.iterations.value().value(), ble_maint::kRecordIterationsBytes);
    return sealed(body);
}

/// Size of a record with the given verifier length, by the format.
// uses-cert: stamp GOLD 2F6A-4D57-82E7-18BB
std::size_t expectedBlobBytes(std::size_t verifierLength)
{
    return ble_maint::kRecordHeaderBytes + ble_maint::kSrpSaltBytes +
           verifierLength + ble_maint::kHashSaltBytes +
           ble_maint::kPasswordHashBytes + ble_maint::kRecordIterationsBytes +
           ble_maint::kRecordChecksumBytes;
}

/// The iteration count of the given number.
// uses-cert: stamp GOLD FDEA-E397-84E8-96E8
std::expected<ble_maint::Pbkdf2Iterations, core::RangeError> iterationsOf(
    std::uint32_t count)
{
    return ble_maint::Pbkdf2Iterations::make(
        core::Id<ble_maint::IterationsTag>{count});
}

/// The sealed blob with its stored iterations replaced.
// uses-cert: stamp GOLD 87BD-8735-350F-6E23
Blob withIterations(const Blob& blob, std::uint32_t count)
{
    Blob body = bodyOf(blob);
    storeLittleEndian(body, body.size() - ble_maint::kRecordIterationsBytes,
                      count, ble_maint::kRecordIterationsBytes);
    return sealed(body);
}

/// The version 2 record stored by the former firmware.
// uses-cert: stamp GOLD F6A0-EAE9-5FBE-1593
Blob legacyBlob()
{
    return Blob(ble_maint_test::kLegacyRecord.begin(),
                ble_maint_test::kLegacyRecord.end());
}

}  // namespace

// uses-cert: stamp GOLD F65D-F55D-6407-D497
TEST(PasswordRecord, ValidRecordIsAccepted)
{
    EXPECT_FALSE(parseRefusal(blobWithVerifier(ble_maint::kSrpSaltBytes))
                     .has_value());
}

// uses-cert: stamp GOLD 4B78-4B02-86F9-F00C
TEST(PasswordRecord, MaximalVerifierRoundTrips)
{
    expectRoundTrip(ble_maint::kSrpVerifierMaxBytes);
}

// uses-cert: stamp GOLD CCA4-6654-2A9B-BEC2
TEST(PasswordRecord, OneByteShortVerifierRoundTrips)
{
    expectRoundTrip(ble_maint::kSrpVerifierMaxBytes - 1);
}

// uses-cert: stamp GOLD 2AFC-FEF3-2B9D-8A3A
TEST(PasswordRecord, SerializedBlobHasExactLength)
{
    EXPECT_EQ(blobWithVerifier(ble_maint::kSrpVerifierMaxBytes - 1).size(),
              expectedBlobBytes(ble_maint::kSrpVerifierMaxBytes - 1));
}

// uses-cert: stamp GOLD 01A2-87F6-2C87-37C3
TEST(PasswordRecord, EmptyVerifierIsRefused)
{
    EXPECT_EQ(makeRefusal(verifierOfLength(0)), RecordError::BadLength);
}

// uses-cert: stamp GOLD 384A-8417-1BCE-5F17
TEST(PasswordRecord, VerifierOneByteAboveMaximumIsRefused)
{
    EXPECT_EQ(makeRefusal(verifierOfLength(
                  ble_maint::kSrpVerifierMaxBytes + 1)),
              RecordError::BadLength);
}

// uses-cert: stamp GOLD 902B-A9B0-1ACA-D83E
TEST(PasswordRecord, TruncatedBlobIsBadLength)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpVerifierMaxBytes);
    blob.pop_back();
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD 0024-7B2E-B403-EEF8
TEST(PasswordRecord, ExtendedBlobIsBadLength)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpVerifierMaxBytes);
    blob.push_back(ble_maint_test::kVerifierFill);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD 21B9-81E3-741E-284B
TEST(PasswordRecord, BlobShorterThanTheMinimumIsBadLength)
{
    const Blob blob(ble_maint::kRecordMinimumBytes - 1, 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD 4637-11FC-EC01-150D
TEST(PasswordRecord, DeclaredLengthOfZeroIsBadLength)
{
    const Blob blob =
        withDeclaredLength(blobWithVerifier(ble_maint::kSrpSaltBytes), 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

/// Declared length of zero, with a body sized and sealed to match it.
// uses-cert: stamp GOLD FB69-6178-2291-66D5
TEST(PasswordRecord, SealedRecordDeclaringZeroIsBadLength)
{
    EXPECT_EQ(parseRefusal(recordDeclaring(0, 0)), RecordError::BadLength);
}

/// Declared length one above the maximum, with a body sized and sealed to
/// match it, so that only the range check can refuse the record.
// uses-cert: stamp GOLD 7A44-311B-5610-B70F
TEST(PasswordRecord, SealedRecordDeclaringAboveMaximumIsBadLength)
{
    const std::size_t aboveMaximum = ble_maint::kSrpVerifierMaxBytes + 1;
    EXPECT_EQ(parseRefusal(recordDeclaring(aboveMaximum, aboveMaximum)),
              RecordError::BadLength);
}

// uses-cert: stamp GOLD 6DB2-B496-A355-AD5C
TEST(PasswordRecord, DeclaredLengthAboveMaximumIsBadLength)
{
    const Blob blob = withDeclaredLength(
        blobWithVerifier(ble_maint::kSrpSaltBytes),
        ble_maint::kSrpVerifierMaxBytes + 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD 0D2C-36AF-C95E-22BA
TEST(PasswordRecord, VersionZeroIsBadVersion)
{
    const Blob blob =
        withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes), 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadVersion);
}

// uses-cert: stamp GOLD 613E-F631-102F-EAD8
TEST(PasswordRecord, TheFormerVersionOneIsBadVersion)
{
    const Blob blob =
        withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes), 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadVersion);
}

// uses-cert: stamp GOLD E472-3B51-CCF8-D43B
TEST(PasswordRecord, ALaterVersionIsNewerNotCorrupt)
{
    const Blob blob = withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes),
                                  ble_maint::kRecordVersion + 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::NewerVersion);
}

/// A newer format may have any size and check: only its version is read.
// uses-cert: stamp GOLD 0D4B-F018-6A2D-3AF7
TEST(PasswordRecord, ALaterVersionOfAnotherLayoutIsStillNewer)
{
    const Blob blob(1, ble_maint::kRecordVersion + 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::NewerVersion);
}

// uses-cert: stamp GOLD 9F40-C183-DF20-E9F7
TEST(PasswordRecord, AnEmptyBlobIsBadLength)
{
    EXPECT_EQ(parseRefusal(Blob{}), RecordError::BadLength);
}

// uses-cert: stamp GOLD 3589-E5E5-97EA-3941
TEST(PasswordRecord, BitFlipInTheHashIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes),
        kVerifierOffset + ble_maint::kSrpSaltBytes);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD C622-FE07-FBD6-A360
TEST(PasswordRecord, RecordWithoutTheHashIsBadLength)
{
    Blob body = bodyOf(blobWithVerifier(ble_maint::kSrpSaltBytes));
    body.resize(body.size() - ble_maint::kHashSaltBytes -
                ble_maint::kPasswordHashBytes);
    EXPECT_EQ(parseRefusal(sealed(body)), RecordError::BadLength);
}

// uses-cert: stamp GOLD AE73-74A9-9747-F0FF
TEST(PasswordRecord, BitFlipInSaltIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes), kSaltOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD B2AC-1EA9-9A8E-8816
TEST(PasswordRecord, BitFlipInVerifierIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes), kVerifierOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD D503-5486-D8A9-460C
TEST(PasswordRecord, BitFlipInChecksumIsBadChecksum)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpSaltBytes);
    const std::size_t checksumOffset = blob.size() -
                                       ble_maint::kRecordChecksumBytes;
    blob = withBitFlipped(blob, checksumOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD 6634-938A-EE6C-F2DF
TEST(PasswordRecord, ALegacyRecordIsReadWithTenThousandIterations)
{
    const auto parsed = PasswordRecord::parse(legacyBlob());
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->hash().iterations.value().value(),
              ble_maint_test::kApprovedLegacyIterations);
    EXPECT_EQ(parsed->verifier().size(), ble_maint::kSrpSaltBytes);
}

// uses-cert: stamp GOLD 9E56-A24B-B740-DA1E
TEST(PasswordRecord, ALegacyRecordIsWrittenBackAsVersionThree)
{
    const auto legacy = PasswordRecord::parse(legacyBlob());
    ASSERT_TRUE(legacy.has_value());
    const Blob written = legacy->serialize();
    EXPECT_EQ(written.front(), ble_maint::kRecordVersion);
    EXPECT_EQ(written.size(),
              legacyBlob().size() + ble_maint::kRecordIterationsBytes);
    const auto again = PasswordRecord::parse(written);
    ASSERT_TRUE(again.has_value());
    EXPECT_EQ(again->hash().hash, legacy->hash().hash);
    EXPECT_EQ(again->hash().iterations, legacy->hash().iterations);
}

// uses-cert: stamp GOLD 6B83-553F-6DB5-C4C9
TEST(PasswordRecord, TheIterationsRoundTrip)
{
    ble_maint::PasswordHash hash = filledHash();
    hash.iterations =
        iterationsOf(ble_maint_test::kOtherIterations).value();
    const auto made = PasswordRecord::make(
        filledSalt(), verifierOfLength(ble_maint::kSrpSaltBytes), hash);
    ASSERT_TRUE(made.has_value());
    const auto parsed = PasswordRecord::parse(made->serialize());
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->hash().iterations, hash.iterations);
}

// uses-cert: stamp GOLD 9C73-DB0D-9576-5194
TEST(PasswordRecord, IterationsOutOfRangeAreACorruptRecord)
{
    const Blob blob = blobWithVerifier(ble_maint::kSrpSaltBytes);
    for (const std::uint32_t count : ble_maint_test::kRefusedIterations) {
        EXPECT_EQ(parseRefusal(withIterations(blob, count)),
                  RecordError::BadChecksum)
            << count;
    }
}

// uses-cert: stamp GOLD ECAB-910C-0B35-0E54
TEST(PasswordRecord, TheBoundsOfTheIterationsAreAccepted)
{
    const Blob blob = blobWithVerifier(ble_maint::kSrpSaltBytes);
    EXPECT_FALSE(parseRefusal(withIterations(
                     blob, ble_maint_test::kApprovedMinIterations)));
    EXPECT_FALSE(parseRefusal(withIterations(
                     blob, ble_maint_test::kApprovedMaxIterations)));
}

// uses-cert: stamp GOLD 9F98-BE1D-201B-8CF4
TEST(Pbkdf2Iterations, OnlyTheApprovedRangeCanBeMade)
{
    EXPECT_TRUE(iterationsOf(ble_maint_test::kApprovedMinIterations));
    EXPECT_TRUE(iterationsOf(ble_maint_test::kApprovedMaxIterations));
    for (const std::uint32_t count : ble_maint_test::kRefusedIterations) {
        EXPECT_FALSE(iterationsOf(count)) << count;
    }
}
