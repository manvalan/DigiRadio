// uses-cert: stamp-file GOLD 98B6-6983-73CC-EF6F
/// @file
/// Streaming search of the safe-image marker.

#include "boot/safe_image_scanner.hpp"

#include <algorithm>

#include "boot/safe_marker_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 701C-E445-B057-40C3
SafeImageScanner::SafeImageScanner() noexcept
    : marker_(decodeMarker()),
      tail_{},
      tailLen_(0),
      scanned_(0),
      found_(false)
{
}

// uses-cert: stamp GOLD 4066-4ACD-92FC-B7F9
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

// uses-cert: stamp GOLD 4856-BBE5-DB55-3AC2
bool SafeImageScanner::found() const noexcept
{
    return found_;
}

// uses-cert: stamp GOLD 1E22-B59A-913D-857B
std::size_t SafeImageScanner::scanned() const noexcept
{
    return scanned_;
}

// uses-cert: stamp GOLD 5FD9-86F8-C329-DF18
void SafeImageScanner::reset() noexcept
{
    tailLen_ = 0;
    scanned_ = 0;
    found_ = false;
}

// uses-cert: stamp GOLD B749-84EF-E7C7-2382
std::array<char, kSafeMarkerLength> SafeImageScanner::decodeMarker() noexcept
{
    std::array<char, kSafeMarkerLength> decoded{};
    for (std::size_t i = 0; i < kSafeMarkerLength; ++i) {
        decoded[i] = static_cast<char>(kSafeMarkerXor[i] ^ kSafeMarkerXorKey);
    }
    return decoded;
}

// uses-cert: stamp GOLD 3389-2615-3BB2-553E
std::span<const std::uint8_t> SafeImageScanner::withinScanLimit(
    std::span<const std::uint8_t> block) const noexcept
{
    const std::size_t remaining = kScanLimitBytes - scanned_;
    return block.first(std::min(block.size(), remaining));
}

// uses-cert: stamp GOLD CA10-B2C3-0E75-2196
char SafeImageScanner::byteAt(
    std::size_t index, std::span<const std::uint8_t> block) const noexcept
{
    if (index < tailLen_) {
        return tail_[index];
    }
    return static_cast<char>(block[index - tailLen_]);
}

// uses-cert: stamp GOLD 946C-1A7B-39E6-89FE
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

// uses-cert: stamp GOLD 0F33-1A70-4238-86D9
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

// uses-cert: stamp GOLD 228B-F705-A73D-04C8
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
