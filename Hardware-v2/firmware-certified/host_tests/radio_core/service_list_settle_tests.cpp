// uses-cert: stamp-file GOLD F721-315D-7013-EE8C
/// @file
/// Host tests of the wait for a settled DAB service list.

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>

#include "radio/scan_constants.hpp"
#include "radio/service_list_settle.hpp"
#include "scan_test_constants.hpp"

namespace {

using radio::ListWait;

/// The tune of the channel.
constexpr core::Instant<core::ms> kTune{core::Delay<core::ms>{0}};

/// A list of count services, numbered from one, plus extra to each id.
// uses-cert: stamp GOLD 3D5D-7B84-FC72-1066
std::optional<radio::ServiceList> listOf(std::size_t count,
                                         std::uint32_t extra = 0)
{
    radio::ServiceList list;
    for (std::size_t each = 1; each <= count; ++each) {
        const auto id = static_cast<std::uint32_t>(each) + extra;
        list.append({.serviceId = radio::DabServiceId{id}});
    }
    return list;
}

/// Notes the list at now and answers the verdict then.
// uses-cert: stamp GOLD 22F8-6BDE-001C-316F
ListWait look(radio::ServiceListSettle& settle,
              const std::optional<radio::ServiceList>& list,
              core::Instant<core::ms> now)
{
    settle.note(list, now);
    return settle.verdict(now);
}

}  // namespace

/// No list yet: wait, then give up at the end of the wait.
// uses-cert: stamp GOLD AB6C-3C9D-96FB-268C
TEST(ServiceListSettle, waitsForAListThatDoesNotCome)
{
    radio::ServiceListSettle settle{kTune};

    EXPECT_EQ(look(settle, std::nullopt, kTune), ListWait::Waiting);
    EXPECT_EQ(look(settle, std::nullopt, kTune + radio::kServiceListWait),
              ListWait::TimedOut);
}

/// A list is taken once it stays the same for kServiceListSettle.
// uses-cert: stamp GOLD 519C-F0AF-3386-4E44
TEST(ServiceListSettle, takesAListThatStaysTheSame)
{
    radio::ServiceListSettle settle{kTune};
    const auto list = listOf(2);
    const auto almost = radio::kServiceListSettle - radio::kScanPollPeriod;

    EXPECT_EQ(look(settle, list, kTune), ListWait::Waiting);
    EXPECT_EQ(look(settle, list, kTune + almost), ListWait::Waiting);
    EXPECT_EQ(look(settle, list, kTune + radio::kServiceListSettle),
              ListWait::Settled);
}

/// R5: the list is taken after one second the same, not a moment before.
// uses-cert: stamp GOLD 498F-35AA-D5E2-7382
TEST(ServiceListSettle, takesTheListAfterOneSecond)
{
    radio::ServiceListSettle settle{kTune};
    const auto list = listOf(2);
    const core::Delay<core::ms> moment{1};

    EXPECT_EQ(look(settle, list, kTune), ListWait::Waiting);
    EXPECT_EQ(look(settle, list, kTune + radio_test::kRequiredSettle - moment),
              ListWait::Waiting);
    EXPECT_EQ(look(settle, list, kTune + radio_test::kRequiredSettle),
              ListWait::Settled);
}

namespace {

/// The time starts again when the list goes from first to second.
// uses-cert: stamp GOLD E6AE-5563-9EC7-AB5F
void expectStartsAgain(const std::optional<radio::ServiceList>& first,
                       const std::optional<radio::ServiceList>& second)
{
    radio::ServiceListSettle settle{kTune};
    const auto later = kTune + radio::kScanPollPeriod;

    EXPECT_EQ(look(settle, first, kTune), ListWait::Waiting);
    EXPECT_EQ(look(settle, second, later), ListWait::Waiting);
    EXPECT_EQ(look(settle, second, kTune + radio::kServiceListSettle),
              ListWait::Waiting);
    EXPECT_EQ(look(settle, second, later + radio::kServiceListSettle),
              ListWait::Settled);
}

}  // namespace

/// Another list, even of as many services, starts the time again.
// uses-cert: stamp GOLD C598-ABA3-ED4E-E88D
TEST(ServiceListSettle, startsAgainWhenTheListChanges)
{
    expectStartsAgain(listOf(2), listOf(2, 2));
}

/// Another list, even with the same sum of ids ({3}, then {1, 2}),
/// starts the time again.
// uses-cert: stamp GOLD BDDF-2997-34A8-7297
TEST(ServiceListSettle, startsAgainWhenOnlyTheCountChanges)
{
    expectStartsAgain(listOf(1, 2), listOf(2));
}

/// An empty list is never taken as settled.
// uses-cert: stamp GOLD 045E-508B-31C1-EBB5
TEST(ServiceListSettle, neverSettlesOnAnEmptyList)
{
    radio::ServiceListSettle settle{kTune};

    EXPECT_EQ(look(settle, listOf(0), kTune), ListWait::Waiting);
    EXPECT_EQ(look(settle, listOf(0), kTune + radio::kServiceListSettle),
              ListWait::Waiting);
}

/// A list still changing at the end of the wait times out.
// uses-cert: stamp GOLD A5E3-038E-D218-015A
TEST(ServiceListSettle, givesUpOnAListThatKeepsChanging)
{
    radio::ServiceListSettle settle{kTune};
    std::uint32_t extra = 0;
    auto now = kTune;
    while (now < kTune + radio::kServiceListWait) {
        EXPECT_EQ(look(settle, listOf(1, extra), now), ListWait::Waiting);
        ++extra;
        now = now + radio::kScanPollPeriod;
    }
    EXPECT_EQ(look(settle, listOf(1, extra), now), ListWait::TimedOut);
}
