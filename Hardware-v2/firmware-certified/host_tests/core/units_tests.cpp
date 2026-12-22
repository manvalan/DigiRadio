// uses-cert: stamp-file GOLD DE34-7C5D-DA0D-4A7C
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
// uses-cert: stamp GOLD DEEC-748B-1841-B2AA
concept Addable = requires(A a, B b) { a + b; };

template <typename A, typename B>
// uses-cert: stamp GOLD 44D0-69F7-5E7F-1252
concept Subtractable = requires(A a, B b) { a - b; };

template <typename A, typename B>
// uses-cert: stamp GOLD 31F3-235A-CE07-906F
concept EqualComparable = requires(A a, B b) { a == b; };

template <typename U>
concept ValidDelay = requires { typename Delay<U>; };

template <typename U>
concept ValidLevel = requires { typename Level<U>; };

template <typename To, typename From>
concept ExactlyConvertible =
    // uses-cert: stamp GOLD D6B0-65BA-0482-3377
    requires(Quantity<From> q) { convertTo<To>(q); };

template <typename To, typename From>
// uses-cert: stamp GOLD BA0C-0BED-5F72-F664
concept Truncatable = requires(Quantity<From> q) { truncateTo<To>(q); };

template <typename U, typename Duration>
// uses-cert: stamp GOLD C136-1BA6-933C-36BD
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
static_assert(!Addable<Temperature<ddegC>, Temperature<ddegC>>);
static_assert(Subtractable<Temperature<ddegC>, Temperature<ddegC>>);
static_assert(!EqualComparable<Temperature<degC>, Level<dB>>);
static_assert(!std::is_constructible_v<Temperature<ddegC>, float>);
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

// uses-cert: stamp GOLD 7564-8ECB-8AC1-3D25
TEST(Quantity, AddsSubtractsAndScalesTheSameUnit)
{
    constexpr Delay<ms> shorter{kShortMs};
    constexpr Delay<ms> longer{kLongMs};
    static_assert((shorter + longer).value() == kShortPlusLongMs);
    EXPECT_EQ((longer - shorter).value(), kLongLessShortMs);
    EXPECT_EQ((shorter * 2).value(), kDoubleShortMs);
}

// uses-cert: stamp GOLD 0B72-DC0F-EC6D-CB4E
TEST(Quantity, ComparesCounts)
{
    constexpr Delay<ms> shorter{kShortMs};
    constexpr Delay<ms> longer{kLongMs};
    EXPECT_LT(shorter, longer);
    EXPECT_EQ(shorter, Delay<ms>{kShortMs});
    EXPECT_NE(shorter, longer);
}

// uses-cert: stamp GOLD A43F-0025-73BB-B76E
TEST(Quantity, ConvertsExactlyToAFinerUnit)
{
    constexpr auto inMs = convertTo<ms>(Delay<s>{kSeconds});
    static_assert(inMs.value() == kSecondsInMs);
    EXPECT_EQ(convertTo<Hz>(Frequency<kHz>{kStationKhz}).value(),
              kStationHz);
    EXPECT_EQ(convertTo<ddB>(Level<dB>{kGainDb}).value(), kGainDdb);
    EXPECT_EQ(convertTo<ddBFS>(Level<dBFS>{kGainDb}).value(), kGainDdb);
}

// uses-cert: stamp GOLD 2290-D282-18D4-7C4A
TEST(Quantity, TemperaturesConvertAndDiffer)
{
    const auto chip = convertTo<ddegC>(Temperature<degC>{kChipDegC});
    EXPECT_EQ(chip, Temperature<ddegC>{kChipDdegC});
    EXPECT_EQ(chip - chip, Temperature<ddegC>{0});
}

// uses-cert: stamp GOLD E9DC-A1D6-AC01-2E4A
TEST(Quantity, DigitalLevelsDifferByAGain)
{
    const Level<dBFS> fullScale{0};
    EXPECT_EQ(gainBetween(fullScale, Level<dBFS>{kGainDb}), Level<dB>{kGainDb});
    const Level<ddBFS> quiet{kGainDdb};
    EXPECT_EQ(gainBetween(quiet, Level<ddBFS>{0}), Level<ddB>{-kGainDdb});
}

// uses-cert: stamp GOLD 5665-BC2E-BAF3-9F02
TEST(Quantity, TruncatesTowardZero)
{
    EXPECT_EQ(truncateTo<s>(Delay<ms>{kUnevenMs}).value(), kUnevenSeconds);
    EXPECT_EQ(truncateTo<s>(Delay<ms>{-kUnevenMs}).value(),
              -kUnevenSeconds);
    EXPECT_EQ(truncateTo<ms>(Delay<s>{kSeconds}).value(), kSecondsInMs);
}

// uses-cert: stamp GOLD 2C64-D7BA-D1EC-B18C
TEST(Quantity, CrossesToChronoAndBack)
{
    constexpr auto time = toChrono(Delay<ms>{kLongMs});
    static_assert(time == std::chrono::milliseconds(kLongMs));
    EXPECT_EQ(fromChrono<ms>(time), Delay<ms>{kLongMs});
    EXPECT_EQ(fromChrono<ms>(std::chrono::seconds(kSeconds)).value(),
              kSecondsInMs);
}

}  // namespace
