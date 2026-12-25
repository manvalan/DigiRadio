// uses-cert: stamp-file GOLD 9C03-ED40-5DD5-B1F9
/// @file
/// Host tests of the units and of the quantities.

#include <chrono>
#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

#include "core/quantity.hpp"
#include "units_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

template <typename A, typename B>
// uses-cert: stamp GOLD 22AE-DFB6-2781-FF0E
concept Addable = requires(A a, B b) { a + b; };

template <typename A, typename B>
// uses-cert: stamp GOLD C8AA-95E8-162A-2C37
concept Subtractable = requires(A a, B b) { a - b; };

template <typename A, typename B>
// uses-cert: stamp GOLD DF89-FF52-65C6-42EE
concept EqualComparable = requires(A a, B b) { a == b; };

template <typename U>
concept ValidDelay = requires { typename Delay<U>; };

template <typename U>
concept ValidLevel = requires { typename Level<U>; };

template <typename To, typename From>
concept ExactlyConvertible =
    // uses-cert: stamp GOLD 3F69-0448-EBF2-C6C5
    requires(Quantity<From> q) { convertTo<To>(q); };

template <typename To, typename From>
// uses-cert: stamp GOLD 5483-0AA5-E4A0-89E4
concept Truncatable = requires(Quantity<From> q) { truncateTo<To>(q); };

template <typename U, typename Duration>
// uses-cert: stamp GOLD 7CE8-7D25-248B-7870
concept FromChronoValid = requires(Duration d) { fromChrono<U>(d); };

static_assert(Addable<Delay<ms>, Delay<ms>>);
static_assert(!Addable<Delay<ms>, Delay<s>>);
static_assert(!Subtractable<Delay<ms>, Delay<s>>);
static_assert(!EqualComparable<Frequency<kHz>, Frequency<Hz>>);
static_assert(ValidDelay<ms> && ValidDelay<s> && ValidDelay<us>);
static_assert(!ValidDelay<kHz>);
static_assert(ValidLevel<dB> && ValidLevel<ddB> && ValidLevel<dBm>);
static_assert(!ValidLevel<ms>);
static_assert(!EqualComparable<Level<dB>, Level<dBm>>);
static_assert(!Addable<Level<dB>, Level<dBm>>);
static_assert(!ExactlyConvertible<dB, dBm>);
static_assert(!Truncatable<dBm, dB>);
static_assert(!ExactlyConvertible<Hz, ms>);
static_assert(ExactlyConvertible<ms, s>);
static_assert(ValidLevel<dBFS> && ValidLevel<ddBFS>);
static_assert(ExactlyConvertible<ddBFS, dBFS>);
static_assert(!ExactlyConvertible<dBFS, ddBFS>);
static_assert(!ExactlyConvertible<ddB, ddBFS>);
static_assert(!EqualComparable<Level<dBFS>, Level<dB>>);
static_assert(!Addable<Level<ddBFS>, Level<ddB>>);
static_assert(!Addable<Level<ddBFS>, Level<dBm>>);
static_assert(!Truncatable<ddB, ddBFS> && !Truncatable<dBFS, dB>);
static_assert(ExactlyConvertible<ddegC, degC>);
static_assert(!ExactlyConvertible<degC, ddegC>);
static_assert(!EqualComparable<TemperatureInterval<degC>, Level<dB>>);
static_assert(!std::is_constructible_v<TemperatureInterval<ddegC>, float>);
static_assert(!std::is_convertible_v<Level<ddBFS>, Level<ddB>>);
static_assert(!Subtractable<Level<dBFS>, Level<dBFS>>);
static_assert(!Subtractable<Level<ddBFS>, Level<ddBFS>>);
static_assert(Subtractable<Level<ddB>, Level<ddB>>);
static_assert(std::is_same_v<decltype(gainBetween(Level<ddBFS>{0},
                                                  Level<ddBFS>{0})),
                             Level<ddB>>);
static_assert(!ExactlyConvertible<s, ms>);
static_assert(!std::is_convertible_v<std::int64_t, Delay<ms>>);
static_assert(!std::is_convertible_v<Delay<ms>, std::int64_t>);
static_assert(!std::is_convertible_v<Delay<s>, Delay<ms>>);
static_assert(!std::is_constructible_v<Delay<ms>, double>);
static_assert(!std::is_constructible_v<Frequency<kHz>, float>);
static_assert(sizeof(Delay<ms>) == sizeof(std::int64_t));
static_assert(sizeof(Frequency<kHz>) == sizeof(std::int32_t));
static_assert(std::is_trivially_copyable_v<Delay<ms>>);
static_assert(FromChronoValid<ms, std::chrono::seconds>);
static_assert(!FromChronoValid<s, std::chrono::milliseconds>);
static_assert(!FromChronoValid<ms, std::chrono::duration<double>>);

static_assert(std::is_same_v<Power<mW>, Quantity<mW>>);
static_assert(std::is_same_v<Charge<mAh>, Quantity<mAh>>);
static_assert(std::is_same_v<Energy<mWh>, Quantity<mWh>>);
static_assert(sizeof(Power<mW>) == sizeof(std::int32_t));
static_assert(!Addable<Power<mW>, Current<mA>>);
static_assert(!Addable<Charge<mAh>, Energy<mWh>>);
static_assert(!EqualComparable<Power<mW>, Energy<mWh>>);
static_assert(!EqualComparable<Charge<mAh>, Current<mA>>);
static_assert(!ExactlyConvertible<mWh, mAh>);
static_assert(!Truncatable<mW, mWh>);
static_assert(!ExactlyConvertible<mA, mAh>);

// uses-cert: stamp GOLD 47D3-1FF3-A43A-8086
TEST(Quantity, AddsSubtractsAndScalesTheSameUnit)
{
    constexpr Delay<ms> shorter{kShortMs};
    constexpr Delay<ms> longer{kLongMs};
    static_assert((shorter + longer).value() == kShortPlusLongMs);
    EXPECT_EQ((longer - shorter).value(), kLongLessShortMs);
    EXPECT_EQ((shorter * 2).value(), kDoubleShortMs);
}

// uses-cert: stamp GOLD D69E-2D08-9F15-799F
TEST(Quantity, ComparesCounts)
{
    constexpr Delay<ms> shorter{kShortMs};
    constexpr Delay<ms> longer{kLongMs};
    EXPECT_LT(shorter, longer);
    EXPECT_EQ(shorter, Delay<ms>{kShortMs});
    EXPECT_NE(shorter, longer);
}

// uses-cert: stamp GOLD B071-0717-620B-2D63
TEST(Quantity, ConvertsExactlyToAFinerUnit)
{
    constexpr auto inMs = convertTo<ms>(Delay<s>{kSeconds});
    static_assert(inMs.value() == kSecondsInMs);
    EXPECT_EQ(convertTo<Hz>(Frequency<kHz>{kStationKhz}).value(),
              kStationHz);
    EXPECT_EQ(convertTo<ddB>(Level<dB>{kGainDb}).value(), kGainDdb);
    EXPECT_EQ(convertTo<ddBFS>(Level<dBFS>{kGainDb}).value(), kGainDdb);
}

// uses-cert: stamp GOLD 7C00-9235-3FA5-5DC2
TEST(Quantity, TemperatureIntervalsConvertExactly)
{
    EXPECT_EQ(convertTo<ddegC>(TemperatureInterval<degC>{kChipDegC}),
              TemperatureInterval<ddegC>{kChipDdegC});
}

// uses-cert: stamp GOLD CF52-995C-8037-4CCA
TEST(Quantity, DigitalLevelsDifferByAGain)
{
    const Level<dBFS> fullScale{0};
    EXPECT_EQ(gainBetween(fullScale, Level<dBFS>{kGainDb}), Level<dB>{kGainDb});
    const Level<ddBFS> quiet{kGainDdb};
    EXPECT_EQ(gainBetween(quiet, Level<ddBFS>{0}), Level<ddB>{-kGainDdb});
}

// uses-cert: stamp GOLD B3F9-B7A8-8E45-4B13
TEST(Quantity, TruncatesTowardZero)
{
    EXPECT_EQ(truncateTo<s>(Delay<ms>{kUnevenMs}).value(), kUnevenSeconds);
    EXPECT_EQ(truncateTo<s>(Delay<ms>{-kUnevenMs}).value(),
              -kUnevenSeconds);
    EXPECT_EQ(truncateTo<ms>(Delay<s>{kSeconds}).value(), kSecondsInMs);
}

// uses-cert: stamp GOLD E6AA-1B2D-8F59-A405
TEST(Quantity, CrossesToChronoAndBack)
{
    constexpr auto time = toChrono(Delay<ms>{kLongMs});
    static_assert(time == std::chrono::milliseconds(kLongMs));
    EXPECT_EQ(fromChrono<ms>(time), Delay<ms>{kLongMs});
    EXPECT_EQ(fromChrono<ms>(std::chrono::seconds(kSeconds)).value(),
              kSecondsInMs);
}

// uses-cert: stamp GOLD BAAC-A62F-7174-3D09
TEST(Quantity, PowerChargeAndEnergyAddAndConvertInTheirOwnUnit)
{
    constexpr Power<mW> load{kLoadMw};
    static_assert((load + load).value() == kTwoLoadsMw);
    EXPECT_EQ(convertTo<mAh>(Charge<mAh>{kCellMah}).value(), kCellMah);
    EXPECT_EQ(truncateTo<mWh>(Energy<mWh>{-kCellMwh}).value(), -kCellMwh);
}

}  // namespace
