// uses-cert: stamp-file GOLD B0A3-978C-E0C6-749B
/// @file
/// Host tests of the safe-image marker scanner.

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "boot/safe_image_scanner.hpp"
#include "boot/safe_marker_constants.hpp"

namespace {

using Bytes = std::vector<std::uint8_t>;

/// The safe marker as text, written out by hand: the scanner must find it
/// after decoding kSafeMarkerXor.
constexpr char kExpectedMarker[] = "DigiRadio-SAFE-%02X%02X";

/// Bytes of filler before and after the marker in the small images.
constexpr std::size_t kSmallPadding = 2;

static_assert(sizeof(kExpectedMarker) - 1 == boot::kSafeMarkerLength,
              "the expected text must have the length of the marker");

/// An image of the given size filled with zeros, holding the marker at
/// position.
// uses-cert: stamp GOLD EFDF-5409-BE74-5E8B
Bytes imageWithMarkerAt(std::size_t size, std::size_t position)
{
    Bytes image(size, 0);
    for (std::size_t i = 0; i < boot::kSafeMarkerLength; ++i) {
        image[position + i] = static_cast<std::uint8_t>(kExpectedMarker[i]);
    }
    return image;
}

/// Feeds the image to the scanner in blocks of the given size.
// uses-cert: stamp GOLD 527F-7DCE-CD03-B233
void feedInBlocks(boot::SafeImageScanner& scanner, const Bytes& image,
                  std::size_t blockSize)
{
    for (std::size_t offset = 0; offset < image.size(); offset += blockSize) {
        const std::size_t left = image.size() - offset;
        const std::size_t length = left < blockSize ? left : blockSize;
        scanner.feed(
            std::span<const std::uint8_t>(image).subspan(offset, length));
    }
}

/// Feeds the image as two blocks, cut after the given number of bytes.
// uses-cert: stamp GOLD 6E88-4179-4664-B009
void feedSplitAt(boot::SafeImageScanner& scanner, const Bytes& image,
                 std::size_t cut)
{
    const std::span<const std::uint8_t> whole(image);
    scanner.feed(whole.first(cut));
    scanner.feed(whole.subspan(cut));
}

/// Position of the marker in an image with the small padding on each side.
constexpr std::size_t kSmallMarkerPosition = kSmallPadding;

/// Size of the small image: padding, marker and padding again.
constexpr std::size_t kSmallImageSize =
    kSmallPadding + boot::kSafeMarkerLength + kSmallPadding;

/// The small image: the marker between two bytes of filler.
// uses-cert: stamp GOLD F575-4F60-42AA-E3D2
Bytes smallImageWithMarker()
{
    return imageWithMarkerAt(kSmallImageSize, kSmallMarkerPosition);
}

}  // namespace

// uses-cert: stamp GOLD 515E-8B36-8117-0CAE
TEST(SafeImageScanner, ImageWithoutMarkerIsNotFound)
{
    boot::SafeImageScanner scanner;
    const Bytes image(boot::kSafeMarkerLength * 2, 0);
    feedInBlocks(scanner, image, boot::kScanChunkBytes);
    EXPECT_FALSE(scanner.found());
    EXPECT_EQ(scanner.scanned(), image.size());
}

// uses-cert: stamp GOLD 24AF-21CB-3630-6FA5
TEST(SafeImageScanner, MarkerAtStartIsFound)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, imageWithMarkerAt(kSmallImageSize, 0),
                 boot::kScanChunkBytes);
    EXPECT_TRUE(scanner.found());
}

// uses-cert: stamp GOLD 3628-88EF-96A8-D5F5
TEST(SafeImageScanner, MarkerInTheMiddleIsFound)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, imageWithMarkerAt(boot::kScanChunkBytes * 2,
                                            boot::kScanChunkBytes),
                 boot::kScanChunkBytes);
    EXPECT_TRUE(scanner.found());
}

// uses-cert: stamp GOLD B820-2127-3DD9-1A4D
TEST(SafeImageScanner, MarkerSplitAtEveryCutIsFound)
{
    const Bytes image = smallImageWithMarker();
    for (std::size_t cut = 1; cut < boot::kSafeMarkerLength; ++cut) {
        boot::SafeImageScanner scanner;
        feedSplitAt(scanner, image, kSmallMarkerPosition + cut);
        EXPECT_TRUE(scanner.found()) << "cut after " << cut << " marker bytes";
    }
}

// uses-cert: stamp GOLD 1FD5-7F13-6ED9-F871
TEST(SafeImageScanner, MarkerSplitInOneByteBlocksIsFound)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, smallImageWithMarker(), 1);
    EXPECT_TRUE(scanner.found());
}

// uses-cert: stamp GOLD 55CB-A211-0623-2043
TEST(SafeImageScanner, MarkerEndingOnTheLastScannedByteIsFound)
{
    constexpr std::size_t position =
        boot::kScanLimitBytes - boot::kSafeMarkerLength;
    boot::SafeImageScanner scanner;
    const Bytes image =
        imageWithMarkerAt(boot::kScanLimitBytes, position);
    feedInBlocks(scanner, image, boot::kScanChunkBytes);
    EXPECT_TRUE(scanner.found());
    EXPECT_EQ(scanner.scanned(), boot::kScanLimitBytes);
}

// uses-cert: stamp GOLD 1F26-B276-8847-D003
TEST(SafeImageScanner, MarkerEndingOneByteAfterTheLimitIsNotFound)
{
    constexpr std::size_t position =
        boot::kScanLimitBytes - boot::kSafeMarkerLength + 1;
    boot::SafeImageScanner scanner;
    const Bytes image =
        imageWithMarkerAt(boot::kScanLimitBytes + boot::kSafeMarkerLength,
                          position);
    feedInBlocks(scanner, image, boot::kScanChunkBytes);
    EXPECT_FALSE(scanner.found());
    EXPECT_EQ(scanner.scanned(), boot::kScanLimitBytes);
}

// uses-cert: stamp GOLD A35E-2FD7-CBD2-1B9F
TEST(SafeImageScanner, MarkerPastTheLimitInOwnBlockIsIgnored)
{
    boot::SafeImageScanner scanner;
    const Bytes image = imageWithMarkerAt(
        boot::kScanLimitBytes + boot::kScanChunkBytes, boot::kScanLimitBytes);
    feedInBlocks(scanner, image, boot::kScanChunkBytes);
    EXPECT_FALSE(scanner.found());
    EXPECT_EQ(scanner.scanned(), boot::kScanLimitBytes);
}

// uses-cert: stamp GOLD 881C-A202-ABAC-1A96
TEST(SafeImageScanner, FoundStaysSetAndStopsCounting)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, smallImageWithMarker(),
                 boot::kScanChunkBytes);
    const std::size_t scannedWhenFound = scanner.scanned();
    scanner.feed(Bytes(boot::kScanChunkBytes, 0));
    EXPECT_TRUE(scanner.found());
    EXPECT_EQ(scanner.scanned(), scannedWhenFound);
}

// uses-cert: stamp GOLD 2B83-C928-B913-3F85
TEST(SafeImageScanner, ResetForgetsFoundAndScannedBytes)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, smallImageWithMarker(),
                 boot::kScanChunkBytes);
    scanner.reset();
    EXPECT_FALSE(scanner.found());
    EXPECT_EQ(scanner.scanned(), 0U);
}

// uses-cert: stamp GOLD A7DB-5FC1-1CA7-1FCA
TEST(SafeImageScanner, ResetDropsTheTailOfThePreviousImage)
{
    const Bytes image = smallImageWithMarker();
    boot::SafeImageScanner scanner;
    scanner.feed(std::span<const std::uint8_t>(image).first(
        kSmallMarkerPosition + boot::kSafeMarkerLength / 2));
    scanner.reset();
    scanner.feed(std::span<const std::uint8_t>(image).subspan(
        kSmallMarkerPosition + boot::kSafeMarkerLength / 2));
    EXPECT_FALSE(scanner.found());
}
