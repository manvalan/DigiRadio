// uses-cert: stamp-file GOLD 5748-881C-089A-C789
/// @file
/// Values of the host tests of recovery_core.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"

namespace recovery_test {

/// A recovery image on the site.
constexpr std::string_view kUrl =
    "https://digiradio.michelebigi.it/firmware/v2/recovery.bin";

/// Addresses no entry may be built from.
constexpr std::array<std::string_view, 8> kRefusedUrls = {
    "http://digiradio.michelebigi.it/firmware/v2/recovery.bin",
    "https://example.org/firmware/v2/recovery.bin",
    "https://digiradio.michelebigi.it.example.org/firmware/v2/a.bin",
    "https://user@digiradio.michelebigi.it/firmware/v2/a.bin",
    "https://digiradio.michelebigi.it/firmware/v1/a.bin",
    "https://digiradio.michelebigi.it/firmware/v2/",
    "https://digiradio.michelebigi.it/firmware/v2/../a.bin",
    "https://digiradio.michelebigi.it/firmware/v2/a.bin?x=y"};

/// Digest of the offered image.
constexpr std::string_view kDigestHex =
    "00ff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab";

/// Digest of another image.
constexpr std::string_view kOtherDigestHex =
    "ffff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab";

/// First and second byte of kDigestHex.
constexpr std::uint8_t kFirstDigestByte = 0x00;
constexpr std::uint8_t kSecondDigestByte = 0xFF;

/// Texts that are no digest: short, long, upper case, not hexadecimal.
constexpr std::array<std::string_view, 4> kRefusedDigests = {
    "00ff",
    "00ff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab00",
    "00FF0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab",
    "0gff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab"};

/// The version the manifest offers, and others it may offer.
constexpr std::string_view kVersion = "v1.2.3";
constexpr std::array<std::string_view, 3> kAcceptedVersions = {
    "v0.13.2", "v1.0.0-rc1", "v10.20.30-beta.2-hotfix"};

/// Texts that are no version vX.Y.Z[-suffix].
constexpr std::array<std::string_view, 10> kRefusedVersions = {
    "",       "v",      "1.2.3",   "V1.2.3",     "v1.2",
    "v1.2.3.", "v01.2.3", "v1.2.3-", "v1.2.3 rc1", "v1.2.3+1"};

/// A length an image may have.
constexpr core::Size<core::bytes> kImageBytes{0x2A123};

/// The whole slot, the largest image.
constexpr core::Size<core::bytes> kSlotBytes{0x400000};

/// One byte more than the slot.
constexpr core::Size<core::bytes> kTooManyBytes{0x400001};

/// No byte at all.
constexpr core::Size<core::bytes> kNoBytes{0};

}  // namespace recovery_test

namespace recovery_test {

/// Tries of a record that has not used them all.
constexpr std::uint8_t kOneAttempt = 1;

/// Every try allowed for one digest.
constexpr std::uint8_t kAllAttempts = 3;

/// Tries of a record with one left.
constexpr std::uint8_t kTwoAttempts = 2;

}  // namespace recovery_test

namespace recovery_test {

/// Length of the image the tests build, as a count.
constexpr std::size_t kImageLength = 0x2A130;

/// Where its marker sits: across an edge of 64 KB.
constexpr std::size_t kMarkerAt = 0x1FFF5;

/// Where a byte of its body is changed.
constexpr std::size_t kBodyByte = 0x12345;

/// Where the magic of the app descriptor starts.
constexpr std::size_t kDescriptorAt = 32;

/// The magic of an image and of its app descriptor, as they are in flash.
constexpr std::byte kImageMagicByte{0xE9};
constexpr std::array<std::byte, 4> kDescriptorBytes = {
    std::byte{0x32}, std::byte{0x54}, std::byte{0xCD}, std::byte{0xAB}};

/// A byte of an erased flash.
constexpr std::byte kErased{0xFF};

/// A byte of the body of the image.
constexpr std::byte kBodyFill{0x5C};

/// Where the header of an image says how many segments it has, and whether
/// a digest follows them; where the length of the first segment is.
constexpr std::size_t kSegmentCountAt = 1;
constexpr std::size_t kHashAppendedAt = 23;
constexpr std::size_t kSegmentLengthAt = 28;

/// Where the data of the first segment starts.
constexpr std::size_t kSegmentDataAt = 32;

/// Bytes of the digest appended to an image.
constexpr std::size_t kDigestLength = 32;

/// The values of those header bytes in an image of one segment.
constexpr std::byte kOneSegment{1};
constexpr std::byte kTwoSegments{2};
constexpr std::byte kHashAppended{1};
constexpr std::byte kNoHash{0};

/// A segment length that runs past the file.
constexpr std::byte kHugeLengthByte{0x7F};

/// Which byte of a segment length is the highest.
constexpr std::size_t kHighByte = 3;

/// The hash of the fake SHA-256: FNV-1a on 64 bits.
constexpr std::uint64_t kFnvBasis = 0xCBF29CE484222325U;
constexpr std::uint64_t kFnvPrime = 0x100000001B3U;
constexpr std::size_t kByteBits = 8;

}  // namespace recovery_test

namespace recovery_test {

/// Fill of the body of the image a slot held before.
constexpr std::byte kOldFill{0x3A};

/// Moves of a whole write: three erases, three of body, the first sector and
/// the read back.
constexpr std::size_t kWriteMoves = 8;

/// Erases of the image of the tests.
constexpr std::size_t kEraseMoves = 3;

/// The move that writes the first sector, counted from one.
constexpr std::size_t kSealingMove = 7;

/// Offsets of the slot the writer must reach.
constexpr core::Size<core::bytes> kChunk{0x10000};
constexpr core::Size<core::bytes> kSector{0x1000};

/// The smallest step between two places.
constexpr core::Size<core::bytes> kOneByte{1};

/// Length of the whole slot, as a count.
constexpr std::size_t kSlotLength = 0x400000;

}  // namespace recovery_test

namespace recovery_test {

/// Ticks of a whole installation: P0, P1, P2, the eight moves and P7.
constexpr std::size_t kInstallTicks = 12;

/// Ticks before the first erase: P0, P1 and P2.
constexpr std::size_t kTicksBeforeErase = 3;

/// Ticks after which the first sector is written.
constexpr std::size_t kTicksUntilSealed = 10;

/// Ticks after which the slot has been read back.
constexpr std::size_t kTicksUntilChecked = 11;

/// Ticks a test never needs more than.
constexpr std::size_t kTickLimit = 32;

}  // namespace recovery_test

namespace recovery_test {

/// The wait after a failed download, and the smallest time before it ends.
constexpr core::Delay<core::ms> kHalfHour{30 * 60 * 1000};
constexpr core::Delay<core::ms> kOneMilli{1};

}  // namespace recovery_test

namespace recovery_test {

/// Persistent operations a start never needs more than.
constexpr std::size_t kCutLimit = 12;

/// The same for a start that also writes the old image back.
constexpr std::size_t kRestoreCutLimit = 24;

/// Where the earlier tries of a story are cut: after the try is counted, and
/// in the first erase.
constexpr std::array<std::size_t, 2> kEarlierCuts = {1, 2};

/// Operations of a first try after which the first sector is written: the
/// count, the mark, three erases, three writes of body and the first sector.
constexpr std::size_t kSealedOperations = 9;

}  // namespace recovery_test

namespace recovery_test {

/// Failed writes of the first sector: every try, then also the restore.
constexpr std::size_t kEveryTryFails = 3;
constexpr std::size_t kTriesAndRestoreFail = 4;

/// Tries of an empty slot well past the last one of an intact slot.
constexpr std::size_t kManyTries = 6;

}  // namespace recovery_test
