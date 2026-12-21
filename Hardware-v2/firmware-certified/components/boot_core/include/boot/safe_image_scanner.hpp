// uses-cert: stamp-file GOLD 8E5E-38AC-0523-CB2E
/// @file
/// Streaming search of the safe-image marker in a firmware image.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "boot/safe_marker_constants.hpp"

namespace boot {

/// Looks for the safe-image marker in an image that arrives block by block.
///
/// A marker may be split across two blocks, so the scanner keeps the last
/// bytes of each block. Only the first kScanLimitBytes of the image are
/// searched, the same bytes the recovery code reads.
// uses-cert: stamp GOLD 6E0A-0687-7865-F739
class SafeImageScanner {
public:
    /// Decodes the marker. A new scanner has seen no bytes.
    SafeImageScanner() noexcept;

    /// Scans the next block of the image. Bytes past the limit are ignored.
    void feed(std::span<const std::uint8_t> block) noexcept;

    /// True once the marker has been found in the scanned bytes.
    [[nodiscard]] bool found() const noexcept;

    /// Number of image bytes scanned, never more than kScanLimitBytes.
    [[nodiscard]] std::size_t scanned() const noexcept;

    /// Forgets all scanned bytes so that the scanner can start another image.
    void reset() noexcept;

private:
    static std::array<char, kSafeMarkerLength> decodeMarker() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> withinScanLimit(
        std::span<const std::uint8_t> block) const noexcept;
    [[nodiscard]] char byteAt(
        std::size_t index, std::span<const std::uint8_t> block) const noexcept;
    [[nodiscard]] bool markerIn(
        std::span<const std::uint8_t> block) const noexcept;
    [[nodiscard]] bool markerAt(
        std::size_t start, std::span<const std::uint8_t> block) const noexcept;
    void keepTail(std::span<const std::uint8_t> block) noexcept;

    std::array<char, kSafeMarkerLength> marker_;
    std::array<char, kSafeMarkerTailLength> tail_;
    std::size_t tailLen_;
    std::size_t scanned_;
    bool found_;
};

}  // namespace boot
