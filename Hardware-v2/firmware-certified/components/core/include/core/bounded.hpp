// uses-cert: stamp-file GOLD EB1D-2098-E877-47E6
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
// uses-cert: stamp GOLD 567D-9837-4CB7-7208
template <typename Value, typename Range>
class Bounded {
public:
    /// The checked value, or the side of the range it falls out of.
    // uses-cert: stamp GOLD 0D19-88EC-903E-ECFF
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
    // uses-cert: stamp GOLD 86F9-B4B9-4D49-C7E6
    [[nodiscard]] static consteval Bounded fixed(Value value)
    {
        if (value < Range::kMin || Range::kMax < value) {
            detail::fixedValueIsOutOfRange();
        }
        return Bounded(value);
    }

    /// The value held.
    // uses-cert: stamp GOLD E446-572F-8410-7DE5
    [[nodiscard]] constexpr Value value() const noexcept { return value_; }

    /// Same value.
    [[nodiscard]] constexpr bool operator==(
        const Bounded &) const noexcept = default;

    /// Order of the values.
    [[nodiscard]] constexpr auto operator<=>(
        const Bounded &) const noexcept = default;

private:
    // uses-cert: stamp GOLD BF18-71E1-3ED0-E30B
    constexpr explicit Bounded(Value value) noexcept : value_(value) {}

    Value value_;
};

}  // namespace core
