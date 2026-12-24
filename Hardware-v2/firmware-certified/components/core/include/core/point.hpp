// uses-cert: stamp-file GOLD AE84-ECEB-E8E8-02A6
/// @file
/// Positions on a scale with an origin: instants and addresses.
#pragma once

#include <compare>

#include "core/quantity.hpp"

namespace core {

/// A position, at a distance from an origin. Positions subtract into a
/// quantity and move by one; two positions never add up.
// uses-cert: stamp GOLD 1CF1-7C64-D110-F67A
template <Unit U, typename Origin>
class Point {
public:
    /// Builds the position at this distance from the origin.
    // uses-cert: stamp GOLD 9931-67A5-1964-5AC2
    constexpr explicit Point(Quantity<U> fromOrigin) noexcept
        : offset_(fromOrigin)
    {
    }

    /// Distance from the origin.
    // uses-cert: stamp GOLD 2A2F-4749-19B2-D980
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
    // uses-cert: stamp GOLD F86A-9E5B-6A8A-535A
    [[nodiscard]] constexpr Quantity<U> operator-(Point other) const noexcept
    {
        return offset_ - other.offset_;
    }

    /// The position this far ahead.
    // uses-cert: stamp GOLD D089-062C-CDA2-5242
    [[nodiscard]] constexpr Point operator+(Quantity<U> step) const noexcept
    {
        return Point(offset_ + step);
    }

    /// The position this far back.
    // uses-cert: stamp GOLD 11E0-3381-565F-D7AC
    [[nodiscard]] constexpr Point operator-(Quantity<U> step) const noexcept
    {
        return Point(offset_ - step);
    }

private:
    Quantity<U> offset_;
};

/// Origin of the monotonic clock: the start of the board.
// uses-cert: stamp GOLD 4DCB-FA7B-C2D8-6C55
struct BootOrigin {};

/// Origin of the flash addresses: the first byte of the flash.
// uses-cert: stamp GOLD A18E-B3A7-464E-F036
struct FlashOrigin {};

/// Origin of the positions in a partition: its first byte.
// uses-cert: stamp GOLD 3164-7A5A-E394-D6E7
struct PartitionOrigin {};

/// Origin of the Celsius scale: the freezing point of water.
// uses-cert: stamp GOLD 7BC5-FF33-4304-60D9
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
