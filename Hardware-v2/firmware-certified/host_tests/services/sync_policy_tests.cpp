// uses-cert: stamp-file GOLD 1A88-4779-66DD-81C4
/// @file
/// Tests of the rules that let a sample replace the one in use.
#include <gtest/gtest.h>

#include <optional>

#include "clock_test_values.hpp"
#include "svc/sync_policy.hpp"

namespace {

using namespace svc_test;
using svc::SyncPolicy;
using svc::SyncRefusal;
using svc::TimeSample;
using svc::TimeSource;

/// What the policy says of the sample when none is in use.
// uses-cert: stamp GOLD BABB-95F5-F61D-E6DE
std::expected<void, SyncRefusal> firstVerdict(std::int64_t utc)
{
    return SyncPolicy::verdict(
        std::nullopt, {utcOf(utc), atMs(kTakenAtMs), TimeSource::App});
}

/// A sample replacing another one, and what the policy must say.
// uses-cert: stamp GOLD AFE7-BB30-5BE7-78DF
struct Replacement {
    TimeSource current;
    TimeSource incoming;
    std::int64_t incomingAtMs;
    std::optional<SyncRefusal> refusal;
};

constexpr Replacement kReplacements[] = {
    {TimeSource::Network, TimeSource::Network, kTakenAtMs,
     SyncRefusal::Outdated},
    {TimeSource::Network, TimeSource::Network, kEarlierMs,
     SyncRefusal::Outdated},
    {TimeSource::Network, TimeSource::Network, kOneHourLaterMs, {}},
    {TimeSource::Dab, TimeSource::Network, kLaterMs, {}},
    {TimeSource::Network, TimeSource::Dab, kLaterMs,
     SyncRefusal::BetterSourceActive},
    {TimeSource::Network, TimeSource::App, kJustBeforeExpiryMs,
     SyncRefusal::BetterSourceActive},
    {TimeSource::Network, TimeSource::App, kExpiryMs, {}},
    {TimeSource::Network, TimeSource::Dab, kEarlierMs,
     SyncRefusal::BetterSourceActive},
    {TimeSource::Dab, TimeSource::App, kLaterMs,
     SyncRefusal::BetterSourceActive},
    {TimeSource::App, TimeSource::Dab, kLaterMs, {}},
    {TimeSource::Retained, TimeSource::App, kLaterMs, {}},
    {TimeSource::App, TimeSource::Retained, kLaterMs,
     SyncRefusal::BetterSourceActive},
};

// uses-cert: stamp GOLD 456B-C324-66D6-D135
TEST(SyncPolicy, RefusesATimeOutsideThePlausibleYears)
{
    EXPECT_EQ(firstVerdict(kLastImplausibleUtc).error(),
              SyncRefusal::Implausible);
    EXPECT_EQ(firstVerdict(kFirstTooLateUtc).error(),
              SyncRefusal::Implausible);
    EXPECT_TRUE(firstVerdict(kFirstPlausibleUtc).has_value());
    EXPECT_TRUE(firstVerdict(kLastPlausibleUtc).has_value());
}

// uses-cert: stamp GOLD 739A-3524-8639-836E
TEST(SyncPolicy, RanksTheSourcesAndLetsThemExpire)
{
    for (const Replacement& row : kReplacements) {
        const auto verdict = SyncPolicy::verdict(
            sampleOf(row.current, kTakenAtMs),
            sampleOf(row.incoming, row.incomingAtMs));
        const std::optional<SyncRefusal> refusal =
            verdict ? std::nullopt : std::optional{verdict.error()};
        EXPECT_EQ(refusal, row.refusal)
            << "row " << (&row - kReplacements);
    }
}

}  // namespace
