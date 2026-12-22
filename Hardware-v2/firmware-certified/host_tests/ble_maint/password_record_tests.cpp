// uses-cert: stamp-file GOLD E140-8846-F277-9F19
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
// uses-cert: stamp GOLD D566-817A-C529-1F81
Salt filledSalt()
{
    Salt salt{};
    salt.fill(ble_maint_test::kSaltFill);
    return salt;
}

/// The hash that checks the current password, with repeated byte values.
// uses-cert: stamp GOLD E898-8C31-CEDF-6EF4
ble_maint::PasswordHash filledHash()
{
    ble_maint::PasswordHash hash{{}, {},
                                 ble_maint::kDefaultPbkdf2Iterations};
    hash.salt.fill(ble_maint_test::kHashSaltFill);
    hash.hash.fill(ble_maint_test::kHashFill);
    return hash;
}

/// A verifier of the given length with one repeated byte value.
// uses-cert: stamp GOLD D630-5EAB-1188-D43E
Blob verifierOfLength(std::size_t length)
{
    return Blob(length, ble_maint_test::kVerifierFill);
}

/// The serialized record of a verifier of the given length.
// uses-cert: stamp GOLD AB8D-31D8-9149-C4E2
Blob blobWithVerifier(std::size_t length)
{
    return PasswordRecord::make(filledSalt(), verifierOfLength(length),
                                filledHash())
        .value()
        .serialize();
}

/// Writes the value in little-endian order over width bytes from offset.
// uses-cert: stamp GOLD 2D59-2816-BE51-5FF9
void storeLittleEndian(Blob& bytes, std::size_t offset, std::uint32_t value,
                       std::size_t width)
{
    for (std::size_t index = 0; index < width; ++index) {
        bytes.at(offset + index) = static_cast<std::uint8_t>(
            value >> (index * ble_maint::kByteBits));
    }
}

/// The body with its checksum appended, so that only the body can be at fault.
// uses-cert: stamp GOLD 8B67-019C-6C38-E9E9
Blob sealed(Blob body)
{
    const std::uint32_t checksum = ble_maint::crc32(body);
    body.resize(body.size() + ble_maint::kRecordChecksumBytes);
    storeLittleEndian(body, body.size() - ble_maint::kRecordChecksumBytes,
                      checksum, ble_maint::kRecordChecksumBytes);
    return body;
}

/// Everything of the blob but its checksum.
// uses-cert: stamp GOLD 5D38-F27C-DF09-CE0A
Blob bodyOf(const Blob& blob)
{
    const auto checksumStart =
        blob.end() - static_cast<std::ptrdiff_t>(
                         ble_maint::kRecordChecksumBytes);
    return Blob(blob.begin(), checksumStart);
}

/// The blob with its version byte replaced and its checksum made valid.
// uses-cert: stamp GOLD 1AB8-42F5-9F05-0486
Blob withVersion(const Blob& blob, std::uint8_t version)
{
    Blob body = bodyOf(blob);
    body.front() = version;
    return sealed(body);
}

/// The blob with its declared verifier length replaced and sealed.
// uses-cert: stamp GOLD F44B-275D-F119-58CA
Blob withDeclaredLength(const Blob& blob, std::uint32_t length)
{
    Blob body = bodyOf(blob);
    storeLittleEndian(body, kLengthOffset, length,
                      ble_maint::kRecordLengthBytes);
    return sealed(body);
}

/// The blob with one bit inverted in the byte at the index.
// uses-cert: stamp GOLD E116-87FA-8F8E-C23C
Blob withBitFlipped(Blob blob, std::size_t index)
{
    blob.at(index) ^= ble_maint_test::kFlipMask;
    return blob;
}

/// The reason the blob is refused, or nothing when it is parsed.
// uses-cert: stamp GOLD 68D3-5F9C-E7CF-68FB
std::optional<RecordError> parseRefusal(const Blob& blob)
{
    const auto parsed = PasswordRecord::parse(blob);
    if (parsed) {
        return std::nullopt;
    }
    return parsed.error();
}

/// The reason the verifier is refused by make(), or nothing when accepted.
// uses-cert: stamp GOLD A252-1961-1F2B-7100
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
// uses-cert: stamp GOLD 7E71-09B2-2373-D050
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
// uses-cert: stamp GOLD 21DE-1911-B310-6A6D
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
// uses-cert: stamp GOLD 5E72-09A7-908D-C516
std::size_t expectedBlobBytes(std::size_t verifierLength)
{
    return ble_maint::kRecordHeaderBytes + ble_maint::kSrpSaltBytes +
           verifierLength + ble_maint::kHashSaltBytes +
           ble_maint::kPasswordHashBytes + ble_maint::kRecordIterationsBytes +
           ble_maint::kRecordChecksumBytes;
}

/// The iteration count of the given number.
// uses-cert: stamp GOLD 0128-CEB3-578E-83CD
std::expected<ble_maint::Pbkdf2Iterations, core::RangeError> iterationsOf(
    std::uint32_t count)
{
    return ble_maint::Pbkdf2Iterations::make(
        core::Id<ble_maint::IterationsTag>{count});
}

/// The sealed blob with its stored iterations replaced.
// uses-cert: stamp GOLD A250-E386-A5B5-D924
Blob withIterations(const Blob& blob, std::uint32_t count)
{
    Blob body = bodyOf(blob);
    storeLittleEndian(body, body.size() - ble_maint::kRecordIterationsBytes,
                      count, ble_maint::kRecordIterationsBytes);
    return sealed(body);
}

/// The version 2 record stored by the former firmware.
// uses-cert: stamp GOLD F318-3377-2818-575B
Blob legacyBlob()
{
    return Blob(ble_maint_test::kLegacyRecord.begin(),
                ble_maint_test::kLegacyRecord.end());
}

}  // namespace

// uses-cert: stamp GOLD 0CE5-4A5E-EB9C-8B18
TEST(PasswordRecord, ValidRecordIsAccepted)
{
    EXPECT_FALSE(parseRefusal(blobWithVerifier(ble_maint::kSrpSaltBytes))
                     .has_value());
}

// uses-cert: stamp GOLD 734B-13A9-BE25-AE3C
TEST(PasswordRecord, MaximalVerifierRoundTrips)
{
    expectRoundTrip(ble_maint::kSrpVerifierMaxBytes);
}

// uses-cert: stamp GOLD 9240-07FC-B465-1431
TEST(PasswordRecord, OneByteShortVerifierRoundTrips)
{
    expectRoundTrip(ble_maint::kSrpVerifierMaxBytes - 1);
}

// uses-cert: stamp GOLD ABD2-6756-9D99-BDEE
TEST(PasswordRecord, SerializedBlobHasExactLength)
{
    EXPECT_EQ(blobWithVerifier(ble_maint::kSrpVerifierMaxBytes - 1).size(),
              expectedBlobBytes(ble_maint::kSrpVerifierMaxBytes - 1));
}

// uses-cert: stamp GOLD 9FE7-9A26-246D-E200
TEST(PasswordRecord, EmptyVerifierIsRefused)
{
    EXPECT_EQ(makeRefusal(verifierOfLength(0)), RecordError::BadLength);
}

// uses-cert: stamp GOLD C840-51A6-8867-80DE
TEST(PasswordRecord, VerifierOneByteAboveMaximumIsRefused)
{
    EXPECT_EQ(makeRefusal(verifierOfLength(
                  ble_maint::kSrpVerifierMaxBytes + 1)),
              RecordError::BadLength);
}

// uses-cert: stamp GOLD 4D37-DA9C-5B43-3938
TEST(PasswordRecord, TruncatedBlobIsBadLength)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpVerifierMaxBytes);
    blob.pop_back();
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD ADAD-FF9A-3778-FE7B
TEST(PasswordRecord, ExtendedBlobIsBadLength)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpVerifierMaxBytes);
    blob.push_back(ble_maint_test::kVerifierFill);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD 6ACA-F724-6C0B-9CC8
TEST(PasswordRecord, BlobShorterThanTheMinimumIsBadLength)
{
    const Blob blob(ble_maint::kRecordMinimumBytes - 1, 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD E970-5102-BA88-CC03
TEST(PasswordRecord, DeclaredLengthOfZeroIsBadLength)
{
    const Blob blob =
        withDeclaredLength(blobWithVerifier(ble_maint::kSrpSaltBytes), 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

/// Declared length of zero, with a body sized and sealed to match it.
// uses-cert: stamp GOLD FCC0-20A8-3BA1-54C2
TEST(PasswordRecord, SealedRecordDeclaringZeroIsBadLength)
{
    EXPECT_EQ(parseRefusal(recordDeclaring(0, 0)), RecordError::BadLength);
}

/// Declared length one above the maximum, with a body sized and sealed to
/// match it, so that only the range check can refuse the record.
// uses-cert: stamp GOLD D235-0F1F-317F-3DD6
TEST(PasswordRecord, SealedRecordDeclaringAboveMaximumIsBadLength)
{
    const std::size_t aboveMaximum = ble_maint::kSrpVerifierMaxBytes + 1;
    EXPECT_EQ(parseRefusal(recordDeclaring(aboveMaximum, aboveMaximum)),
              RecordError::BadLength);
}

// uses-cert: stamp GOLD CA04-2471-603A-3595
TEST(PasswordRecord, DeclaredLengthAboveMaximumIsBadLength)
{
    const Blob blob = withDeclaredLength(
        blobWithVerifier(ble_maint::kSrpSaltBytes),
        ble_maint::kSrpVerifierMaxBytes + 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadLength);
}

// uses-cert: stamp GOLD 019C-B23B-7579-D9F3
TEST(PasswordRecord, VersionZeroIsBadVersion)
{
    const Blob blob =
        withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes), 0);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadVersion);
}

// uses-cert: stamp GOLD 5A7F-DF04-4389-DB2D
TEST(PasswordRecord, TheFormerVersionOneIsBadVersion)
{
    const Blob blob =
        withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes), 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadVersion);
}

// uses-cert: stamp GOLD FF63-139A-E003-6723
TEST(PasswordRecord, ALaterVersionIsNewerNotCorrupt)
{
    const Blob blob = withVersion(blobWithVerifier(ble_maint::kSrpSaltBytes),
                                  ble_maint::kRecordVersion + 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::NewerVersion);
}

/// A newer format may have any size and check: only its version is read.
// uses-cert: stamp GOLD 7F1B-3203-D39B-898E
TEST(PasswordRecord, ALaterVersionOfAnotherLayoutIsStillNewer)
{
    const Blob blob(1, ble_maint::kRecordVersion + 1);
    EXPECT_EQ(parseRefusal(blob), RecordError::NewerVersion);
}

// uses-cert: stamp GOLD DBB1-511E-AD1A-7FE8
TEST(PasswordRecord, AnEmptyBlobIsBadLength)
{
    EXPECT_EQ(parseRefusal(Blob{}), RecordError::BadLength);
}

// uses-cert: stamp GOLD DDD3-5ED3-E50D-C85E
TEST(PasswordRecord, BitFlipInTheHashIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes),
        kVerifierOffset + ble_maint::kSrpSaltBytes);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD 82F7-94F7-D88D-E2AF
TEST(PasswordRecord, RecordWithoutTheHashIsBadLength)
{
    Blob body = bodyOf(blobWithVerifier(ble_maint::kSrpSaltBytes));
    body.resize(body.size() - ble_maint::kHashSaltBytes -
                ble_maint::kPasswordHashBytes);
    EXPECT_EQ(parseRefusal(sealed(body)), RecordError::BadLength);
}

// uses-cert: stamp GOLD F765-49B1-63A0-4099
TEST(PasswordRecord, BitFlipInSaltIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes), kSaltOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD 8F0D-D0A9-6774-831A
TEST(PasswordRecord, BitFlipInVerifierIsBadChecksum)
{
    const Blob blob = withBitFlipped(
        blobWithVerifier(ble_maint::kSrpSaltBytes), kVerifierOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD 3CA0-D832-25F8-18B7
TEST(PasswordRecord, BitFlipInChecksumIsBadChecksum)
{
    Blob blob = blobWithVerifier(ble_maint::kSrpSaltBytes);
    const std::size_t checksumOffset = blob.size() -
                                       ble_maint::kRecordChecksumBytes;
    blob = withBitFlipped(blob, checksumOffset);
    EXPECT_EQ(parseRefusal(blob), RecordError::BadChecksum);
}

// uses-cert: stamp GOLD C1DC-8B0B-332E-627D
TEST(PasswordRecord, ALegacyRecordIsReadWithTenThousandIterations)
{
    const auto parsed = PasswordRecord::parse(legacyBlob());
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->hash().iterations.value().value(),
              ble_maint_test::kApprovedLegacyIterations);
    EXPECT_EQ(parsed->verifier().size(), ble_maint::kSrpSaltBytes);
}

// uses-cert: stamp GOLD 6D53-3C71-7349-A570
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

// uses-cert: stamp GOLD 4845-747F-3AA5-F687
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

// uses-cert: stamp GOLD B699-3673-7B72-D5C9
TEST(PasswordRecord, IterationsOutOfRangeAreACorruptRecord)
{
    const Blob blob = blobWithVerifier(ble_maint::kSrpSaltBytes);
    for (const std::uint32_t count : ble_maint_test::kRefusedIterations) {
        EXPECT_EQ(parseRefusal(withIterations(blob, count)),
                  RecordError::BadChecksum)
            << count;
    }
}

// uses-cert: stamp GOLD D18D-DCE2-10CB-F116
TEST(PasswordRecord, TheBoundsOfTheIterationsAreAccepted)
{
    const Blob blob = blobWithVerifier(ble_maint::kSrpSaltBytes);
    EXPECT_FALSE(parseRefusal(withIterations(
                     blob, ble_maint_test::kApprovedMinIterations)));
    EXPECT_FALSE(parseRefusal(withIterations(
                     blob, ble_maint_test::kApprovedMaxIterations)));
}

// uses-cert: stamp GOLD 9060-3105-46C3-B538
TEST(Pbkdf2Iterations, OnlyTheApprovedRangeCanBeMade)
{
    EXPECT_TRUE(iterationsOf(ble_maint_test::kApprovedMinIterations));
    EXPECT_TRUE(iterationsOf(ble_maint_test::kApprovedMaxIterations));
    for (const std::uint32_t count : ble_maint_test::kRefusedIterations) {
        EXPECT_FALSE(iterationsOf(count)) << count;
    }
}
