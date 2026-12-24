// uses-cert: stamp-file GOLD B325-9536-EBD9-5AA0
/// @file
/// A region of the flash: where it starts and how long it is.
#pragma once

#include <expected>

#include "core/bounded.hpp"
#include "core/point.hpp"

namespace core {

/// A non-empty run of flash bytes; the end is not part of it.
// uses-cert: stamp GOLD 59F0-7FD6-C612-5E7C
class FlashRegion {
public:
    /// The region, or BelowMin when the length is not positive.
    // uses-cert: stamp GOLD F84D-B3B5-C82E-AF9B
    [[nodiscard]] static constexpr std::expected<FlashRegion, RangeError> make(
        FlashOffset start, Size<bytes> length) noexcept
    {
        if (length <= Size<bytes>{0}) {
            return std::unexpected(RangeError::BelowMin);
        }
        return FlashRegion(start, length);
    }

    /// First address of the region.
    // uses-cert: stamp GOLD 8103-2766-28BE-0AD8
    [[nodiscard]] constexpr FlashOffset start() const noexcept
    {
        return start_;
    }

    /// Bytes of the region.
    // uses-cert: stamp GOLD 21D2-7749-97BB-7502
    [[nodiscard]] constexpr Size<bytes> length() const noexcept
    {
        return length_;
    }

    /// First address past the region.
    // uses-cert: stamp GOLD F028-06BC-DEFF-98E5
    [[nodiscard]] constexpr FlashOffset end() const noexcept
    {
        return start_ + length_;
    }

    /// Whether some byte belongs to both; adjacent regions do not.
    // uses-cert: stamp GOLD 3434-3DD0-65EC-F749
    [[nodiscard]] constexpr bool overlaps(FlashRegion other) const noexcept
    {
        return start_ < other.end() && other.start_ < end();
    }

    /// Whether the address is one of the bytes of the region.
    // uses-cert: stamp GOLD 19A7-6729-C820-EA1F
    [[nodiscard]] constexpr bool contains(FlashOffset offset) const noexcept
    {
        return start_ <= offset && offset < end();
    }

    /// Same start and length.
    [[nodiscard]] constexpr bool operator==(
        const FlashRegion &) const noexcept = default;

private:
    // uses-cert: stamp GOLD 5F5D-9750-21DB-F397
    constexpr FlashRegion(FlashOffset start, Size<bytes> length) noexcept
        : start_(start), length_(length)
    {
    }

    FlashOffset start_;
    Size<bytes> length_;
};

}  // namespace core
