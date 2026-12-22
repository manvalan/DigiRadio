// uses-cert: stamp-file GOLD A93F-2747-9551-8E02
/// @file
/// A region of the flash: where it starts and how long it is.
#pragma once

#include <expected>

#include "core/bounded.hpp"
#include "core/point.hpp"

namespace core {

/// A non-empty run of flash bytes; the end is not part of it.
// uses-cert: stamp GOLD 142F-C42F-5AF6-B3E3
class FlashRegion {
public:
    /// The region, or BelowMin when the length is not positive.
    // uses-cert: stamp GOLD D896-915C-958A-09DA
    [[nodiscard]] static constexpr std::expected<FlashRegion, RangeError> make(
        FlashOffset start, Size<bytes> length) noexcept
    {
        if (length <= Size<bytes>{0}) {
            return std::unexpected(RangeError::BelowMin);
        }
        return FlashRegion(start, length);
    }

    /// First address of the region.
    // uses-cert: stamp GOLD 7B97-D557-5DB3-B2BE
    [[nodiscard]] constexpr FlashOffset start() const noexcept
    {
        return start_;
    }

    /// Bytes of the region.
    // uses-cert: stamp GOLD CB60-5861-3DB9-E3D5
    [[nodiscard]] constexpr Size<bytes> length() const noexcept
    {
        return length_;
    }

    /// First address past the region.
    // uses-cert: stamp GOLD C7FF-87C4-023B-C2E7
    [[nodiscard]] constexpr FlashOffset end() const noexcept
    {
        return start_ + length_;
    }

    /// Whether some byte belongs to both; adjacent regions do not.
    // uses-cert: stamp GOLD B07F-BDC3-EC90-CA7E
    [[nodiscard]] constexpr bool overlaps(FlashRegion other) const noexcept
    {
        return start_ < other.end() && other.start_ < end();
    }

    /// Whether the address is one of the bytes of the region.
    // uses-cert: stamp GOLD 038B-025E-54CB-F20B
    [[nodiscard]] constexpr bool contains(FlashOffset offset) const noexcept
    {
        return start_ <= offset && offset < end();
    }

    /// Same start and length.
    [[nodiscard]] constexpr bool operator==(
        const FlashRegion &) const noexcept = default;

private:
    // uses-cert: stamp GOLD 9FD8-BE47-269A-F4EC
    constexpr FlashRegion(FlashOffset start, Size<bytes> length) noexcept
        : start_(start), length_(length)
    {
    }

    FlashOffset start_;
    Size<bytes> length_;
};

}  // namespace core
