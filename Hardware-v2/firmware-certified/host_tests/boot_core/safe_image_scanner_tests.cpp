// uses-cert: stamp-file GOLD 0351-2123-CEFF-03B3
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
// uses-cert: stamp GOLD E1DE-4FDA-6312-031B
Bytes imageWithMarkerAt(std::size_t size, std::size_t position)
{
    Bytes image(size, 0);
    for (std::size_t i = 0; i < boot::kSafeMarkerLength; ++i) {
        image[position + i] = static_cast<std::uint8_t>(kExpectedMarker[i]);
    }
    return image;
}

/// Feeds the image to the scanner in blocks of the given size.
// uses-cert: stamp GOLD 1B0D-753A-A732-3A7D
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
// uses-cert: stamp GOLD 70C8-543C-0110-48FD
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
// uses-cert: stamp GOLD 81BA-7B53-C7BA-7DB8
Bytes smallImageWithMarker()
{
    return imageWithMarkerAt(kSmallImageSize, kSmallMarkerPosition);
}

}  // namespace

// uses-cert: stamp GOLD 8D2C-A4B7-3B3C-779A
TEST(SafeImageScanner, ImageWithoutMarkerIsNotFound)
{
    boot::SafeImageScanner scanner;
    const Bytes image(boot::kSafeMarkerLength * 2, 0);
    feedInBlocks(scanner, image, boot::kScanChunkBytes);
    EXPECT_FALSE(scanner.found());
    EXPECT_EQ(scanner.scanned(), image.size());
}

// uses-cert: stamp GOLD 460B-5464-4197-DB8C
TEST(SafeImageScanner, MarkerAtStartIsFound)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, imageWithMarkerAt(kSmallImageSize, 0),
                 boot::kScanChunkBytes);
    EXPECT_TRUE(scanner.found());
}

// uses-cert: stamp GOLD 38B3-ABA7-386D-02F8
TEST(SafeImageScanner, MarkerInTheMiddleIsFound)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, imageWithMarkerAt(boot::kScanChunkBytes * 2,
                                            boot::kScanChunkBytes),
                 boot::kScanChunkBytes);
    EXPECT_TRUE(scanner.found());
}

// uses-cert: stamp GOLD 3640-3952-1649-2972
TEST(SafeImageScanner, MarkerSplitAtEveryCutIsFound)
{
    const Bytes image = smallImageWithMarker();
    for (std::size_t cut = 1; cut < boot::kSafeMarkerLength; ++cut) {
        boot::SafeImageScanner scanner;
        feedSplitAt(scanner, image, kSmallMarkerPosition + cut);
        EXPECT_TRUE(scanner.found()) << "cut after " << cut << " marker bytes";
    }
}

// uses-cert: stamp GOLD C206-E5D2-22CF-18FC
TEST(SafeImageScanner, MarkerSplitInOneByteBlocksIsFound)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, smallImageWithMarker(), 1);
    EXPECT_TRUE(scanner.found());
}

// uses-cert: stamp GOLD F4FC-8DD7-DF71-345F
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

// uses-cert: stamp GOLD A757-7200-EE0D-0DD8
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

// uses-cert: stamp GOLD 1975-36B2-28F9-A3CD
TEST(SafeImageScanner, MarkerPastTheLimitInOwnBlockIsIgnored)
{
    boot::SafeImageScanner scanner;
    const Bytes image = imageWithMarkerAt(
        boot::kScanLimitBytes + boot::kScanChunkBytes, boot::kScanLimitBytes);
    feedInBlocks(scanner, image, boot::kScanChunkBytes);
    EXPECT_FALSE(scanner.found());
    EXPECT_EQ(scanner.scanned(), boot::kScanLimitBytes);
}

// uses-cert: stamp GOLD DB89-02E1-4FAB-C113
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

// uses-cert: stamp GOLD 1165-D851-B6B2-083E
TEST(SafeImageScanner, ResetForgetsFoundAndScannedBytes)
{
    boot::SafeImageScanner scanner;
    feedInBlocks(scanner, smallImageWithMarker(),
                 boot::kScanChunkBytes);
    scanner.reset();
    EXPECT_FALSE(scanner.found());
    EXPECT_EQ(scanner.scanned(), 0U);
}

// uses-cert: stamp GOLD B215-EF78-8A68-E70D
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
