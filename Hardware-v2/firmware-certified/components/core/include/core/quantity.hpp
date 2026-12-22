// uses-cert: stamp-file GOLD 36C2-A8E2-6233-8900
/// @file
/// A number that carries its unit in its type, and explicit conversions.
#pragma once

#include <chrono>
#include <compare>
#include <concepts>
#include <ratio>

#include "core/units.hpp"

namespace core {

/// A count of units; only quantities of the same unit combine.
// uses-cert: stamp GOLD DB68-087A-0482-61FB
template <Unit U>
class Quantity {
public:
    /// Integer that holds the count.
    using Rep = typename U::Rep;

    /// Builds the quantity from a count of units.
    // uses-cert: stamp GOLD 1DE9-E3C5-2973-8EBE
    constexpr explicit Quantity(Rep count) noexcept : count_(count) {}

    /// A fractional count would be truncated silently, so it is refused.
    template <std::floating_point F>
    explicit Quantity(F count) = delete;

    /// The count of units.
    // uses-cert: stamp GOLD C528-505A-8A3B-7C0B
    [[nodiscard]] constexpr Rep value() const noexcept { return count_; }

    /// Same count.
    [[nodiscard]] constexpr bool operator==(
        const Quantity &) const noexcept = default;

    /// Order of the counts.
    [[nodiscard]] constexpr auto operator<=>(
        const Quantity &) const noexcept = default;

    /// Sum; the result must fit the representation. Two temperatures
    /// on the Celsius scale do not add up, so they have no sum.
    // uses-cert: stamp GOLD 26F3-2425-4364-3A55
    [[nodiscard]] constexpr Quantity operator+(Quantity other) const noexcept
        requires(!UnitOf<U, dim::Temperature>)
    {
        return Quantity(count_ + other.count_);
    }

    /// Difference; the result must fit the representation. Two digital
    /// levels differ by a gain, not by a level: use gainBetween for them.
    // uses-cert: stamp GOLD 4366-38DF-D2F9-FCB8
    [[nodiscard]] constexpr Quantity operator-(Quantity other) const noexcept
        requires(!UnitOf<U, dim::DigitalLevel>)
    {
        return Quantity(count_ - other.count_);
    }

    /// Multiple by a pure number; the result must fit the representation.
    // uses-cert: stamp GOLD 3FD0-2C7C-6CDD-8024
    [[nodiscard]] constexpr Quantity operator*(Rep factor) const noexcept
    {
        return Quantity(count_ * factor);
    }

private:
    Rep count_;
};

/// A duration.
template <UnitOf<dim::Time> U>
using Delay = Quantity<U>;

/// A frequency.
template <UnitOf<dim::Frequency> U>
using Frequency = Quantity<U>;

/// A unit of level, relative or absolute.
template <typename U>
concept LevelUnit = UnitOf<U, dim::Gain> || UnitOf<U, dim::PowerLevel> ||
                    UnitOf<U, dim::VoltageLevel> ||
                    UnitOf<U, dim::DigitalLevel>;

/// A level: a gain in dB or ddB, a power in dBm, a signal in dBuV, or a
/// digital audio level in dBFS or ddBFS.
template <LevelUnit U>
using Level = Quantity<U>;

/// Gain that takes one digital level to another, in dB: a gain, not a
/// level, so it never reads as a dBFS value.
// uses-cert: stamp GOLD F03F-AF1E-1C41-4973
[[nodiscard]] constexpr Level<dB> gainBetween(
    Level<dBFS> from, Level<dBFS> to) noexcept
{
    return Level<dB>(to.value() - from.value());
}

/// Gain that takes one digital level to another, in tenths of a dB.
// uses-cert: stamp GOLD FF2B-31F9-D65F-6AE6
[[nodiscard]] constexpr Level<ddB> gainBetween(
    Level<ddBFS> from, Level<ddBFS> to) noexcept
{
    return Level<ddB>(to.value() - from.value());
}

/// A temperature on the Celsius scale; the difference of two is a
/// temperature in the same unit.
template <UnitOf<dim::Temperature> U>
using Temperature = Quantity<U>;

/// An electric current.
template <UnitOf<dim::Current> U>
using Current = Quantity<U>;

/// An electric potential.
template <UnitOf<dim::Voltage> U>
using Voltage = Quantity<U>;

/// A relative frequency error.
template <UnitOf<dim::Deviation> U>
using Deviation = Quantity<U>;

/// A share of a whole.
template <UnitOf<dim::Fraction> U>
using Ratio = Quantity<U>;

/// An amount of memory.
template <UnitOf<dim::Storage> U>
using Size = Quantity<U>;

/// A rate of symbols on a serial line.
template <UnitOf<dim::SymbolRate> U>
using SymbolRate = Quantity<U>;

/// Two units of the same dimension.
template <typename From, typename To>
concept SameDimension =
    Unit<From> && UnitOf<To, typename From::Dimension>;

/// True when a count at one scale is a whole count at another.
template <typename From, typename To>
concept WholeScale = std::ratio_divide<From, To>::den == 1;

/// Exact conversion: it compiles only when the factor is a whole number.
template <Unit To, Unit From>
    requires SameDimension<From, To> &&
             WholeScale<typename From::Scale, typename To::Scale>
// uses-cert: stamp GOLD 1DF6-3F96-A0CE-0160
[[nodiscard]] constexpr Quantity<To> convertTo(Quantity<From> from) noexcept
{
    using Factor =
        std::ratio_divide<typename From::Scale, typename To::Scale>;
    using Rep = typename To::Rep;
    return Quantity<To>(static_cast<Rep>(from.value() * Factor::num));
}

/// Lossy conversion within a dimension: truncates toward zero.
template <Unit To, Unit From>
    requires SameDimension<From, To>
// uses-cert: stamp GOLD 709C-988D-121D-1CB8
[[nodiscard]] constexpr Quantity<To> truncateTo(Quantity<From> from) noexcept
{
    using Factor =
        std::ratio_divide<typename From::Scale, typename To::Scale>;
    using Rep = typename To::Rep;
    return Quantity<To>(
        static_cast<Rep>(from.value() * Factor::num / Factor::den));
}

/// The same duration as a std::chrono value, for the IDF shells.
template <UnitOf<dim::Time> U>
// uses-cert: stamp GOLD 180B-6C95-B0F7-DD82
[[nodiscard]] constexpr auto toChrono(Delay<U> delay) noexcept
{
    return std::chrono::duration<typename U::Rep, typename U::Scale>(
        delay.value());
}

/// Exact conversion from a std::chrono duration with a signed count.
template <UnitOf<dim::Time> U, std::signed_integral R, typename P>
    requires WholeScale<P, typename U::Scale>
// uses-cert: stamp GOLD 831C-01B3-C9A4-4619
[[nodiscard]] constexpr Delay<U> fromChrono(
    std::chrono::duration<R, P> time) noexcept
{
    using Factor = std::ratio_divide<P, typename U::Scale>;
    return Delay<U>(time.count() * Factor::num);
}

}  // namespace core
