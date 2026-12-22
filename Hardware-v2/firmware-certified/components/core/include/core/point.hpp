// uses-cert: stamp-file GOLD 65C4-D2B5-8B88-BAFB
/// @file
/// Positions on a scale with an origin: instants and addresses.
#pragma once

#include <compare>

#include "core/quantity.hpp"

namespace core {

/// A position, at a distance from an origin. Positions subtract into a
/// quantity and move by one; two positions never add up.
// uses-cert: stamp GOLD 65ED-3083-8DDB-F24D
template <Unit U, typename Origin>
class Point {
public:
    /// Builds the position at this distance from the origin.
    // uses-cert: stamp GOLD DAC8-806A-E5E5-1C1B
    constexpr explicit Point(Quantity<U> fromOrigin) noexcept
        : offset_(fromOrigin)
    {
    }

    /// Distance from the origin.
    // uses-cert: stamp GOLD 39CD-7BF0-8C91-2D0D
    [[nodiscard]] constexpr Quantity<U> fromOrigin() const noexcept
    {
        return offset_;
    }

    /// Same position.
    [[nodiscard]] constexpr bool operator==(
        const Point &) const noexcept = default;

    /// Order along the scale.
    [[nodiscard]] constexpr auto operator<=>(
        const Point &) const noexcept = default;

    /// Signed distance from the other position to this one.
    // uses-cert: stamp GOLD 3FD5-9254-B3DC-7546
    [[nodiscard]] constexpr Quantity<U> operator-(Point other) const noexcept
    {
        return offset_ - other.offset_;
    }

    /// The position this far ahead.
    // uses-cert: stamp GOLD 8867-0B77-A804-3899
    [[nodiscard]] constexpr Point operator+(Quantity<U> step) const noexcept
    {
        return Point(offset_ + step);
    }

    /// The position this far back.
    // uses-cert: stamp GOLD 9F13-A163-4B5C-E30C
    [[nodiscard]] constexpr Point operator-(Quantity<U> step) const noexcept
    {
        return Point(offset_ - step);
    }

private:
    Quantity<U> offset_;
};

/// Origin of the monotonic clock: the start of the board.
// uses-cert: stamp GOLD B4F4-E000-2302-21CE
struct BootOrigin {};

/// Origin of the flash addresses: the first byte of the flash.
// uses-cert: stamp GOLD B810-72ED-A0FE-E3C5
struct FlashOrigin {};

/// Origin of the positions in a partition: its first byte.
// uses-cert: stamp GOLD 7592-0665-1FE5-4319
struct PartitionOrigin {};

/// Origin of the Celsius scale: the freezing point of water.
// uses-cert: stamp GOLD DB06-2851-16E9-44A5
struct CelsiusOrigin {};

/// A temperature reading on the Celsius scale. Two readings differ by a
/// TemperatureInterval; they never add up.
template <UnitOf<dim::Temperature> U>
using Temperature = Point<U, CelsiusOrigin>;

/// A reading of the monotonic clock.
template <UnitOf<dim::Time> U>
using Instant = Point<U, BootOrigin>;

/// An address in flash.
using FlashOffset = Point<bytes, FlashOrigin>;


/// An address inside a partition.
using PartitionOffset = Point<bytes, PartitionOrigin>;

}  // namespace core
