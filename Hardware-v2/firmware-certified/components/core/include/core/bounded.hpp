// uses-cert: stamp-file GOLD 852A-F4EE-A294-30FB
/// @file
/// A value that is always inside its range.
#pragma once

#include <compare>
#include <cstdint>
#include <expected>

namespace core {

/// Why a value was refused.
enum class RangeError : std::uint8_t {
    /// Smaller than the minimum of the range.
    BelowMin,
    /// Larger than the maximum of the range.
    AboveMax,
    /// Inside the range but not present on the chip.
    Gap
};

namespace detail {

/// Never defined: a call in a constant evaluation stops the compilation.
void fixedValueIsOutOfRange() noexcept;

}  // namespace detail

/// A Value within [Range::kMin, Range::kMax], both included.
// uses-cert: stamp GOLD 2CEB-A316-C1A8-BC5B
template <typename Value, typename Range>
class Bounded {
public:
    /// The checked value, or the side of the range it falls out of.
    // uses-cert: stamp GOLD 78D8-CA2E-A9AA-A9BF
    [[nodiscard]] static constexpr std::expected<Bounded, RangeError> make(
        Value value) noexcept
    {
        if (value < Range::kMin) {
            return std::unexpected(RangeError::BelowMin);
        }
        if (Range::kMax < value) {
            return std::unexpected(RangeError::AboveMax);
        }
        return Bounded(value);
    }

    /// A constant: out of range is a compile error.
    // uses-cert: stamp GOLD 95A5-1697-300A-64B6
    [[nodiscard]] static consteval Bounded fixed(Value value)
    {
        if (value < Range::kMin || Range::kMax < value) {
            detail::fixedValueIsOutOfRange();
        }
        return Bounded(value);
    }

    /// The value held.
    // uses-cert: stamp GOLD 5FEE-93B6-54B6-8297
    [[nodiscard]] constexpr Value value() const noexcept { return value_; }

    /// Same value.
    [[nodiscard]] constexpr bool operator==(
        const Bounded &) const noexcept = default;

    /// Order of the values.
    [[nodiscard]] constexpr auto operator<=>(
        const Bounded &) const noexcept = default;

private:
    // uses-cert: stamp GOLD EC18-F1AF-BD7A-8BAD
    constexpr explicit Bounded(Value value) noexcept : value_(value) {}

    Value value_;
};

}  // namespace core
