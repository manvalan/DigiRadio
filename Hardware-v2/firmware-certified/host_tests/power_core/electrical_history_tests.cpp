// uses-cert: stamp-file GOLD 0040-BC6C-356E-1ED5
/// @file
/// Host tests of the ring of one sample a minute.

#include <gtest/gtest.h>

#include "electrical_test_constants.hpp"
#include "power/electrical_constants.hpp"
#include "power/electrical_history.hpp"

namespace {

using power::ElectricalHistory;
using power::ElectricalSample;
using power::SampleFlag;
using power::UptimeMinute;
using power_test::kFirstMinute;

/// Fills the history with consecutive minutes from the first one.
// uses-cert: stamp GOLD 6B65-9D56-61B6-635A
void fill(ElectricalHistory& history, std::uint32_t first, std::size_t count)
{
    for (std::size_t at = 0; at < count; ++at) {
        history.push(
            UptimeMinute{first + static_cast<std::uint32_t>(at)}, {});
    }
}

}  // namespace

static_assert(sizeof(ElectricalSample) == power::kSampleBytes);
static_assert(power::kHistorySamples * sizeof(ElectricalSample) ==
              power::kHistoryBytes);

// uses-cert: stamp GOLD 112A-FEB5-3817-968E
TEST(ElectricalHistory, IsEmptyAtTheStart)
{
    const ElectricalHistory history;
    EXPECT_EQ(history.size(), 0U);
    EXPECT_FALSE(history.latest().has_value());
    EXPECT_EQ(history.since(UptimeMinute{0}), 0U);
}

// uses-cert: stamp GOLD 834F-6066-F387-CC0F
TEST(ElectricalHistory, GivesTheSamplesOldestFirst)
{
    ElectricalHistory history;
    fill(history, kFirstMinute, power_test::kFewMinutes);
    ASSERT_EQ(history.size(), power_test::kFewMinutes);
    EXPECT_EQ(history.minuteAt(0), UptimeMinute{kFirstMinute});
    EXPECT_EQ(history.latest()->minute.value(),
              kFirstMinute + power_test::kFewMinutes - 1);
}

// uses-cert: stamp GOLD 28D7-59F9-C3B9-298B
TEST(ElectricalHistory, DropsTheOldestWhenFull)
{
    ElectricalHistory history;
    fill(history, kFirstMinute,
         power::kHistorySamples + power_test::kExtraPushes);
    EXPECT_EQ(history.size(), power::kHistorySamples);
    EXPECT_EQ(history.minuteAt(0),
              UptimeMinute{kFirstMinute + power_test::kExtraPushes});
    EXPECT_EQ(history.minuteAt(history.size() - 1).value(),
              kFirstMinute + power::kHistorySamples +
                  power_test::kExtraPushes - 1);
}

// uses-cert: stamp GOLD E1F1-2E20-9270-A9E6
TEST(ElectricalHistory, FindsTheFirstSampleFromAMinute)
{
    ElectricalHistory history;
    fill(history, kFirstMinute, power_test::kFewMinutes);
    EXPECT_EQ(history.since(UptimeMinute{0}), 0U);
    EXPECT_EQ(history.since(UptimeMinute{kFirstMinute + 1}), 1U);
    EXPECT_EQ(history.since(UptimeMinute{kFirstMinute +
                                         power_test::kFewMinutes}),
              history.size());
}

// uses-cert: stamp GOLD AE19-CBD1-C0F5-C49D
TEST(ElectricalHistory, KeepsTheFullMinutePastTheTwoBytesOfASample)
{
    ElectricalHistory history;
    fill(history, power_test::kWrapStartMinute, power_test::kWrapMinutes);
    EXPECT_EQ(history.minuteAt(0),
              UptimeMinute{power_test::kWrapStartMinute});
    EXPECT_EQ(history.since(
                  UptimeMinute{power_test::kWrapStartMinute + 1}),
              1U);
}

// uses-cert: stamp GOLD 51C0-4C50-331D-E9A7
TEST(ElectricalHistory, MarksTheInputSeenOnTheLatestSample)
{
    ElectricalHistory history;
    history.noteUsb();
    EXPECT_EQ(history.size(), 0U);
    fill(history, kFirstMinute, power_test::kFewMinutes);
    history.noteUsb();
    EXPECT_TRUE(history.latest()->flags.has(SampleFlag::VbusPresent));
    EXPECT_TRUE(history.latest()->flags.has(SampleFlag::VbusRead));
    EXPECT_FALSE(history.at(0).flags.has(SampleFlag::VbusPresent));
}
