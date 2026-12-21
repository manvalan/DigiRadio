// uses-cert: stamp-file GOLD E74E-F1BC-B28C-D8C9
/// @file
/// Streaming search of the safe-image marker.

#include "boot/safe_image_scanner.hpp"

#include <algorithm>

#include "boot/safe_marker_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 9E36-582E-0DF9-1F0A
SafeImageScanner::SafeImageScanner() noexcept
    : marker_(decodeMarker()),
      tail_{},
      tailLen_(0),
      scanned_(0),
      found_(false)
{
}

// uses-cert: stamp GOLD 3B7B-74E9-EC93-079D
void SafeImageScanner::feed(std::span<const std::uint8_t> block) noexcept
{
    if (found_) {
        return;
    }
    const std::span<const std::uint8_t> readable = withinScanLimit(block);
    found_ = markerIn(readable);
    keepTail(readable);
    scanned_ += readable.size();
}

// uses-cert: stamp GOLD F483-521B-5EE4-E5B8
bool SafeImageScanner::found() const noexcept
{
    return found_;
}

// uses-cert: stamp GOLD 8A3F-FCC8-4CE3-0A17
std::size_t SafeImageScanner::scanned() const noexcept
{
    return scanned_;
}

// uses-cert: stamp GOLD 728C-937C-FBDF-B9F6
void SafeImageScanner::reset() noexcept
{
    tailLen_ = 0;
    scanned_ = 0;
    found_ = false;
}

// uses-cert: stamp GOLD 0B84-F74D-1E55-0CF1
std::array<char, kSafeMarkerLength> SafeImageScanner::decodeMarker() noexcept
{
    std::array<char, kSafeMarkerLength> decoded{};
    for (std::size_t i = 0; i < kSafeMarkerLength; ++i) {
        decoded[i] = static_cast<char>(kSafeMarkerXor[i] ^ kSafeMarkerXorKey);
    }
    return decoded;
}

// uses-cert: stamp GOLD FFCC-7F17-033E-5E75
std::span<const std::uint8_t> SafeImageScanner::withinScanLimit(
    std::span<const std::uint8_t> block) const noexcept
{
    const std::size_t remaining = kScanLimitBytes - scanned_;
    return block.first(std::min(block.size(), remaining));
}

// uses-cert: stamp GOLD EE2A-2899-CCD5-8539
char SafeImageScanner::byteAt(
    std::size_t index, std::span<const std::uint8_t> block) const noexcept
{
    if (index < tailLen_) {
        return tail_[index];
    }
    return static_cast<char>(block[index - tailLen_]);
}

// uses-cert: stamp GOLD 2D44-3F63-9F7F-7817
bool SafeImageScanner::markerIn(
    std::span<const std::uint8_t> block) const noexcept
{
    const std::size_t windowLen = tailLen_ + block.size();
    for (std::size_t start = 0; start + kSafeMarkerLength <= windowLen;
         ++start) {
        if (markerAt(start, block)) {
            return true;
        }
    }
    return false;
}

// uses-cert: stamp GOLD A0A8-6977-F33B-A5E7
bool SafeImageScanner::markerAt(
    std::size_t start, std::span<const std::uint8_t> block) const noexcept
{
    for (std::size_t offset = 0; offset < kSafeMarkerLength; ++offset) {
        if (byteAt(start + offset, block) != marker_[offset]) {
            return false;
        }
    }
    return true;
}

// uses-cert: stamp GOLD 83EC-E350-EBC4-E82C
void SafeImageScanner::keepTail(std::span<const std::uint8_t> block) noexcept
{
    const std::size_t windowLen = tailLen_ + block.size();
    const std::size_t keep = std::min(windowLen, kSafeMarkerTailLength);
    std::array<char, kSafeMarkerTailLength> next{};
    for (std::size_t i = 0; i < keep; ++i) {
        next[i] = byteAt(windowLen - keep + i, block);
    }
    tail_ = next;
    tailLen_ = keep;
}

}  // namespace boot
