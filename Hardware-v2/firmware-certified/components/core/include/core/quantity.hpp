// uses-cert: stamp-file GOLD B227-1190-4CE4-AAE3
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
// uses-cert: stamp GOLD 1C4A-2791-DE8D-D210
template <Unit U>
class Quantity {
public:
    /// Integer that holds the count.
    using Rep = typename U::Rep;

    /// Builds the quantity from a count of units.
    // uses-cert: stamp GOLD FE25-5CC1-CFFF-7BDA
    constexpr explicit Quantity(Rep count) noexcept : count_(count) {}

    /// A fractional count would be truncated silently, so it is refused.
    template <std::floating_point F>
    explicit Quantity(F count) = delete;

    /// The count of units.
    // uses-cert: stamp GOLD 11B5-496E-D878-CC7A
    [[nodiscard]] constexpr Rep value() const noexcept { return count_; }

    /// Same count.
    [[nodiscard]] constexpr bool operator==(
        const Quantity &) const noexcept = default;

    /// Order of the counts.
    [[nodiscard]] constexpr auto operator<=>(
        const Quantity &) const noexcept = default;

    /// Sum; the result must fit the representation.
    // uses-cert: stamp GOLD F736-65D4-F154-3E86
    [[nodiscard]] constexpr Quantity operator+(Quantity other) const noexcept
    {
        return Quantity(count_ + other.count_);
    }

    /// Difference; the result must fit the representation. Two digital
    /// levels differ by a gain, not by a level: use gainBetween for them.
    // uses-cert: stamp GOLD 433A-B633-FE69-1912
    [[nodiscard]] constexpr Quantity operator-(Quantity other) const noexcept
        requires(!UnitOf<U, dim::DigitalLevel>)
    {
        return Quantity(count_ - other.count_);
    }

    /// Multiple by a pure number; the result must fit the representation.
    // uses-cert: stamp GOLD 49E1-CBB2-4B43-1F08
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
// uses-cert: stamp GOLD 5B52-FF38-B8E5-8E7A
[[nodiscard]] constexpr Level<dB> gainBetween(
    Level<dBFS> from, Level<dBFS> to) noexcept
{
    return Level<dB>(to.value() - from.value());
}

/// Gain that takes one digital level to another, in tenths of a dB.
// uses-cert: stamp GOLD 30E0-0115-7B78-B045
[[nodiscard]] constexpr Level<ddB> gainBetween(
    Level<ddBFS> from, Level<ddBFS> to) noexcept
{
    return Level<ddB>(to.value() - from.value());
}

/// A temperature interval: the difference between two temperatures.
template <UnitOf<dim::Temperature> U>
using TemperatureInterval = Quantity<U>;

/// An electric current.
template <UnitOf<dim::Current> U>
using Current = Quantity<U>;

/// An electric potential.
template <UnitOf<dim::Voltage> U>
using Voltage = Quantity<U>;

/// A rate of energy.
template <UnitOf<dim::Power> U>
using Power = Quantity<U>;

/// An electric charge.
template <UnitOf<dim::Charge> U>
using Charge = Quantity<U>;

/// An amount of energy.
template <UnitOf<dim::Energy> U>
using Energy = Quantity<U>;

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
// uses-cert: stamp GOLD CCAC-C5C1-0CC2-2797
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
// uses-cert: stamp GOLD 4B8C-A2F4-C75D-E52C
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
// uses-cert: stamp GOLD DE06-E649-FECC-53B1
[[nodiscard]] constexpr auto toChrono(Delay<U> delay) noexcept
{
    return std::chrono::duration<typename U::Rep, typename U::Scale>(
        delay.value());
}

/// Exact conversion from a std::chrono duration with a signed count.
template <UnitOf<dim::Time> U, std::signed_integral R, typename P>
    requires WholeScale<P, typename U::Scale>
// uses-cert: stamp GOLD EE9B-0B9A-34A5-D8FB
[[nodiscard]] constexpr Delay<U> fromChrono(
    std::chrono::duration<R, P> time) noexcept
{
    using Factor = std::ratio_divide<P, typename U::Scale>;
    return Delay<U>(time.count() * Factor::num);
}

}  // namespace core
