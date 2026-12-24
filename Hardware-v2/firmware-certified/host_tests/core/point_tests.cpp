// uses-cert: stamp-file GOLD A9A3-564B-6CDD-9FDC
/// @file
/// Host tests of the positions: instants and flash addresses.

#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

#include "core/point.hpp"
#include "point_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

template <typename A, typename B>
// uses-cert: stamp GOLD 0EB5-07D1-4726-CB98
concept Addable = requires(A a, B b) { a + b; };

template <typename A, typename B>
// uses-cert: stamp GOLD 74D7-AD59-18F6-05C8
concept Subtractable = requires(A a, B b) { a - b; };

template <typename U>
concept ValidInstant = requires { typename Instant<U>; };

static_assert(ValidInstant<ms> && ValidInstant<us>);
static_assert(!ValidInstant<kHz>);
static_assert(!Addable<Instant<ms>, Instant<ms>>);
static_assert(!Addable<FlashOffset, FlashOffset>);
static_assert(!Addable<Instant<ms>, Delay<s>>);
static_assert(!Subtractable<Instant<ms>, Instant<us>>);
static_assert(!Subtractable<Delay<ms>, Instant<ms>>);
static_assert(!std::is_convertible_v<Delay<ms>, Instant<ms>>);
static_assert(!std::is_convertible_v<FlashOffset, Size<bytes>>);
static_assert(!Addable<Temperature<ddegC>, Temperature<ddegC>>);
static_assert(!Subtractable<Temperature<ddegC>, Temperature<degC>>);
static_assert(!Addable<Temperature<ddegC>, TemperatureInterval<degC>>);
static_assert(std::is_same_v<decltype(std::declval<Temperature<ddegC>>() -
                                      std::declval<Temperature<ddegC>>()),
                             TemperatureInterval<ddegC>>);
static_assert(!std::is_convertible_v<TemperatureInterval<ddegC>,
                                     Temperature<ddegC>>);
static_assert(sizeof(Instant<ms>) == sizeof(std::int64_t));
static_assert(std::is_trivially_copyable_v<Instant<ms>>);

// uses-cert: stamp GOLD BF55-FAAB-59EA-0663
TEST(Point, TheDifferenceOfTwoInstantsIsADelay)
{
    constexpr Instant<ms> early{Delay<ms>{kEarlyMs}};
    constexpr Instant<ms> late{Delay<ms>{kLateMs}};
    static_assert(late - early == Delay<ms>{kElapsedMs});
    EXPECT_EQ((early - late).value(), -kElapsedMs);
}

// uses-cert: stamp GOLD 4020-F27B-9EC8-0663
TEST(Point, MovesByADelay)
{
    constexpr Instant<ms> early{Delay<ms>{kEarlyMs}};
    constexpr Instant<ms> late{Delay<ms>{kLateMs}};
    EXPECT_EQ(early + Delay<ms>{kElapsedMs}, late);
    EXPECT_EQ(late - Delay<ms>{kElapsedMs}, early);
    EXPECT_LT(early, late);
}

// uses-cert: stamp GOLD 5B24-DDED-2F86-4B49
TEST(Point, KeepsCountingPastThirtyTwoBits)
{
    constexpr Instant<ms> later{Delay<ms>{kPastWrapMs}};
    EXPECT_EQ(later.fromOrigin().value(), kPastWrapMs);
}

// uses-cert: stamp GOLD 4B29-624E-7F36-7E3E
TEST(Point, AFlashOffsetMovesByASize)
{
    constexpr FlashOffset image{Size<bytes>{kImageAddress}};
    constexpr FlashOffset next = image + Size<bytes>{kBlockBytes};
    EXPECT_EQ(next.fromOrigin().value(), kNextAddress);
    EXPECT_EQ(next - image, Size<bytes>{kBlockBytes});
}

// uses-cert: stamp GOLD 81ED-AD82-CA03-DEB6
TEST(Point, TwoTemperaturesDifferByAnInterval)
{
    const Temperature<ddegC> cold{TemperatureInterval<ddegC>{kColdDdegC}};
    const Temperature<ddegC> warm{TemperatureInterval<ddegC>{kWarmDdegC}};
    const TemperatureInterval<ddegC> warming{kWarmingDdegC};
    EXPECT_EQ(warm - cold, warming);
    EXPECT_EQ(cold + warming, warm);
}

}  // namespace
