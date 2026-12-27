// uses-cert: stamp-file GOLD C588-D23B-7B44-5E20
/// @file
/// Host tests of the power epoch, the bounded identifiers and the volumes.

#include <algorithm>
#include <cstdint>
#include <type_traits>
#include <vector>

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
// uses-cert: stamp GOLD A952-EC64-B6D4-D36D
concept Addable = requires(T a, T b) { a + b; };

template <typename T>
// uses-cert: stamp GOLD 7AE9-A20E-8933-5AAA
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
// uses-cert: stamp GOLD 5C3D-CEC4-43EB-85E0
auto checked(Raw raw)
{
    using Value = decltype(std::declval<Checked>().value());
    return Checked::make(Value{raw});
}

// uses-cert: stamp GOLD B0F6-29FF-9A33-43A5
TEST(PowerEpoch, ChangesAtEveryPowerUp)
{
    const PowerEpoch second = PowerEpoch::first().next();
    EXPECT_EQ(PowerEpoch::first(), PowerEpoch::first());
    EXPECT_EQ(second, PowerEpoch::first().next());
    EXPECT_NE(second, second.next());
    EXPECT_NE(second, PowerEpoch::first());
}

// uses-cert: stamp GOLD 9023-EFB2-BA3C-372A
TEST(SlotIndex, AcceptsOnlyTheTwoSlots)
{
    EXPECT_TRUE(checked<SlotIndex>(std::uint8_t{0}).has_value());
    EXPECT_TRUE(checked<SlotIndex>(kLastSlot).has_value());
    EXPECT_EQ(checked<SlotIndex>(kPastLastSlot).error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD 7C78-3F17-E503-1A46
TEST(TcpPort, RefusesOnlyTheReservedPort)
{
    EXPECT_EQ(checked<TcpPort>(kReservedPort).error(), RangeError::BelowMin);
    EXPECT_TRUE(checked<TcpPort>(kFirstPort).has_value());
    EXPECT_EQ(checked<TcpPort>(kLastPort)->value().value(), kLastPort);
}

// uses-cert: stamp GOLD 3E8D-4A0B-A5A4-C1D1
TEST(WifiChannel, AcceptsTheItalianChannels)
{
    EXPECT_EQ(checked<WifiChannel>(kNoChannel).error(), RangeError::BelowMin);
    EXPECT_TRUE(checked<WifiChannel>(kFirstChannel).has_value());
    EXPECT_TRUE(checked<WifiChannel>(kLastChannel).has_value());
    EXPECT_EQ(checked<WifiChannel>(kPastLastChannel).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD 8521-F1AF-4431-5715
TEST(TaskPriority, LeavesTheIdlePriorityOut)
{
    EXPECT_EQ(checked<TaskPriority>(kIdlePriority).error(),
              RangeError::BelowMin);
    EXPECT_TRUE(checked<TaskPriority>(kFirstPriority).has_value());
    EXPECT_TRUE(checked<TaskPriority>(kLastPriority).has_value());
    EXPECT_EQ(checked<TaskPriority>(kPastLastPriority).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD 4DDF-6B8C-1B28-D02F
TEST(CpuCore, AcceptsOnlyTheTwoCores)
{
    EXPECT_TRUE(checked<CpuCore>(std::uint8_t{0}).has_value());
    EXPECT_TRUE(checked<CpuCore>(kLastCore).has_value());
    EXPECT_EQ(checked<CpuCore>(kPastLastCore).error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD 19AD-E822-9B3C-AA09
TEST(VolumeLevel, GoesFromMinusEightyToPlusTwelveDecibels)
{
    EXPECT_EQ(checked<VolumeLevel>(kBelowQuietest).error(),
              RangeError::BelowMin);
    EXPECT_TRUE(checked<VolumeLevel>(kQuietest).has_value());
    EXPECT_TRUE(checked<VolumeLevel>(kLoudest).has_value());
    EXPECT_EQ(checked<VolumeLevel>(kPastLoudest).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD 866D-F72F-6B3B-20E2
TEST(StartupVolume, NeverStartsLoud)
{
    EXPECT_EQ(checked<StartupVolume>(kBelowQuietest).error(),
              RangeError::BelowMin);
    EXPECT_TRUE(checked<StartupVolume>(kQuietest).has_value());
    EXPECT_TRUE(checked<StartupVolume>(kLoudestStart).has_value());
    EXPECT_EQ(checked<StartupVolume>(kPastLoudestStart).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD B8BD-AEF7-666E-4C32
TEST(SharedIds, KeepTheirRawForm)
{
    EXPECT_EQ(UartPort{kSampleUart}.value(), kSampleUart);
    const Ipv4Address address{kSampleIpv4};
    EXPECT_TRUE(std::ranges::equal(address.bytes(), kSampleIpv4));
}

// uses-cert: stamp GOLD B74E-B8A8-50FA-A640
TEST(PartitionOffset, MovesInsideItsPartition)
{
    const PartitionOffset start{Size<bytes>{0}};
    const Size<bytes> step{kSamplePartitionStep};
    EXPECT_EQ((start + step).fromOrigin(), step);
    EXPECT_EQ((start + step) - start, step);
}

}  // namespace

// uses-cert: stamp GOLD 1139-7901-A038-D43C
TEST(PowerEpoch, SaysWhetherAnAlarmCausedThePowerUp)
{
    const PowerEpoch byAlarm = PowerEpoch::first().next(core::PoweredBy::Alarm);
    EXPECT_EQ(PowerEpoch::first().poweredBy(), core::PoweredBy::Other);
    EXPECT_EQ(PowerEpoch::first().next().poweredBy(), core::PoweredBy::Other);
    EXPECT_EQ(byAlarm.poweredBy(), core::PoweredBy::Alarm);
    EXPECT_EQ(byAlarm.next().poweredBy(), core::PoweredBy::Other);
    EXPECT_NE(byAlarm, PowerEpoch::first().next());
    EXPECT_NE(byAlarm, PowerEpoch::first());
}

/// The cause takes no step from the count: every power-up, whoever caused
/// it, is a new epoch, and the same count with another cause is another.
// uses-cert: stamp GOLD E70B-6BF1-C9CC-F85C
TEST(PowerEpoch, TheCauseTakesNoStepFromTheCount)
{
    std::vector<PowerEpoch> seen{PowerEpoch::first()};
    for (int step = 0; step < core_test::kEpochSteps; ++step) {
        const auto cause = step % 2 == 0 ? core::PoweredBy::Alarm
                                         : core::PoweredBy::Other;
        seen.push_back(seen.back().next(cause));
        EXPECT_EQ(seen.back().poweredBy(), cause);
    }
    for (std::size_t later = 1; later < seen.size(); ++later) {
        EXPECT_EQ(std::ranges::count(seen, seen[later]), 1);
    }
    EXPECT_NE(PowerEpoch::first().next(core::PoweredBy::Alarm),
              PowerEpoch::first().next(core::PoweredBy::Other));
}
