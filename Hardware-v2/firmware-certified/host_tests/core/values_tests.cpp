// uses-cert: stamp-file GOLD 660B-FA92-6E18-395F
/// @file
/// Host tests of the power epoch, the bounded identifiers and the volumes.

#include <algorithm>
#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

#include "core/id_ranges.hpp"
#include "core/link_state.hpp"
#include "core/point.hpp"
#include "core/power_epoch.hpp"
#include "core/unit_ranges.hpp"
#include "values_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

template <typename T>
// uses-cert: stamp GOLD 1D48-9FA4-38E0-32A4
concept Addable = requires(T a, T b) { a + b; };

template <typename T>
// uses-cert: stamp GOLD 254C-83F5-ECCC-3911
concept Orderable = requires(T a, T b) { a < b; };

static_assert(!Orderable<PowerEpoch>);
static_assert(!Addable<PowerEpoch>);
static_assert(!std::is_default_constructible_v<PowerEpoch>);
static_assert(!std::is_constructible_v<PowerEpoch, std::uint32_t>);
static_assert(PowerEpoch::first() != PowerEpoch::first().next());
static_assert(!Addable<SlotIndex>);
static_assert(!Addable<VolumeLevel>);
static_assert(!std::is_same_v<SlotIndex, CpuCore>);
static_assert(!std::is_same_v<VolumeLevel, StartupVolume>);
static_assert(!std::is_constructible_v<PartitionOffset, FlashOffset>);
static_assert(LinkState::Down != LinkState::Up);

/// The bounded value built from a raw number.
template <typename Checked, typename Raw>
// uses-cert: stamp GOLD 75B9-509F-393E-367F
auto checked(Raw raw)
{
    using Value = decltype(std::declval<Checked>().value());
    return Checked::make(Value{raw});
}

// uses-cert: stamp GOLD 3628-C9C0-A338-D9D0
TEST(PowerEpoch, ChangesAtEveryPowerUp)
{
    const PowerEpoch second = PowerEpoch::first().next();
    EXPECT_EQ(PowerEpoch::first(), PowerEpoch::first());
    EXPECT_EQ(second, PowerEpoch::first().next());
    EXPECT_NE(second, second.next());
    EXPECT_NE(second, PowerEpoch::first());
}

// uses-cert: stamp GOLD BE50-1A00-4FDE-A073
TEST(PowerEpoch, OfACountOfPowerUpsMatchesTheStepsFromTheFirst)
{
    EXPECT_EQ(PowerEpoch::ofPowerUps(0), PowerEpoch::first());
    EXPECT_EQ(PowerEpoch::ofPowerUps(1), PowerEpoch::first().next());
}

// uses-cert: stamp GOLD 5999-3269-0E8C-9C5C
TEST(SlotIndex, AcceptsOnlyTheTwoSlots)
{
    EXPECT_TRUE(checked<SlotIndex>(std::uint8_t{0}).has_value());
    EXPECT_TRUE(checked<SlotIndex>(kLastSlot).has_value());
    EXPECT_EQ(checked<SlotIndex>(kPastLastSlot).error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD 25B9-B69F-52EF-5CAA
TEST(TcpPort, RefusesOnlyTheReservedPort)
{
    EXPECT_EQ(checked<TcpPort>(kReservedPort).error(), RangeError::BelowMin);
    EXPECT_TRUE(checked<TcpPort>(kFirstPort).has_value());
    EXPECT_EQ(checked<TcpPort>(kLastPort)->value().value(), kLastPort);
}

// uses-cert: stamp GOLD 5508-227F-F7F1-8C26
TEST(WifiChannel, AcceptsTheItalianChannels)
{
    EXPECT_EQ(checked<WifiChannel>(kNoChannel).error(), RangeError::BelowMin);
    EXPECT_TRUE(checked<WifiChannel>(kFirstChannel).has_value());
    EXPECT_TRUE(checked<WifiChannel>(kLastChannel).has_value());
    EXPECT_EQ(checked<WifiChannel>(kPastLastChannel).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD 15D2-8475-F189-54DB
TEST(TaskPriority, LeavesTheIdlePriorityOut)
{
    EXPECT_EQ(checked<TaskPriority>(kIdlePriority).error(),
              RangeError::BelowMin);
    EXPECT_TRUE(checked<TaskPriority>(kFirstPriority).has_value());
    EXPECT_TRUE(checked<TaskPriority>(kLastPriority).has_value());
    EXPECT_EQ(checked<TaskPriority>(kPastLastPriority).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD 4E9D-C3B7-3728-7661
TEST(CpuCore, AcceptsOnlyTheTwoCores)
{
    EXPECT_TRUE(checked<CpuCore>(std::uint8_t{0}).has_value());
    EXPECT_TRUE(checked<CpuCore>(kLastCore).has_value());
    EXPECT_EQ(checked<CpuCore>(kPastLastCore).error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD E84B-8849-110E-A674
TEST(VolumeLevel, GoesFromMinusEightyToPlusTwelveDecibels)
{
    EXPECT_EQ(checked<VolumeLevel>(kBelowQuietest).error(),
              RangeError::BelowMin);
    EXPECT_TRUE(checked<VolumeLevel>(kQuietest).has_value());
    EXPECT_TRUE(checked<VolumeLevel>(kLoudest).has_value());
    EXPECT_EQ(checked<VolumeLevel>(kPastLoudest).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD 3D82-A9E6-2270-C33C
TEST(StartupVolume, NeverStartsLoud)
{
    EXPECT_EQ(checked<StartupVolume>(kBelowQuietest).error(),
              RangeError::BelowMin);
    EXPECT_TRUE(checked<StartupVolume>(kQuietest).has_value());
    EXPECT_TRUE(checked<StartupVolume>(kLoudestStart).has_value());
    EXPECT_EQ(checked<StartupVolume>(kPastLoudestStart).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD AAB7-FFB0-2B33-79DC
TEST(SharedIds, KeepTheirRawForm)
{
    EXPECT_EQ(UartPort{kSampleUart}.value(), kSampleUart);
    const Ipv4Address address{kSampleIpv4};
    EXPECT_TRUE(std::ranges::equal(address.bytes(), kSampleIpv4));
}

// uses-cert: stamp GOLD 4D2C-CC7F-33B9-0980
TEST(PartitionOffset, MovesInsideItsPartition)
{
    const PartitionOffset start{Size<bytes>{0}};
    const Size<bytes> step{kSamplePartitionStep};
    EXPECT_EQ((start + step).fromOrigin(), step);
    EXPECT_EQ((start + step) - start, step);
}

}  // namespace
