// uses-cert: stamp-file GOLD F4CE-DDC3-A369-814E
/// @file
/// Tests of the round that carries the samples from the sources to the sink.
#include <gtest/gtest.h>

#include <array>
#include <vector>

#include "clock_test_values.hpp"
#include "fake_time_source.hpp"
#include "svc/clock.hpp"
#include "svc/time_sync.hpp"

namespace {

using namespace svc_test;
using svc::ITimeSource;
using svc::TimeSample;
using svc::TimeSource;

/// Keeps every sample offered and refuses them all.
// uses-cert: stamp GOLD 4426-D9DB-8129-79A8
class RefusingSink final : public svc::ITimeSink {
public:
    // uses-cert: stamp GOLD F2A7-0D04-F012-52CF
    std::expected<void, svc::SyncRefusal> offer(
        const TimeSample& sample) override
    {
        offered_.push_back(sample);
        return std::unexpected(svc::SyncRefusal::Outdated);
    }

    /// The samples, in the order of the offers.
    // uses-cert: stamp GOLD E150-0EC6-9BD7-1926
    [[nodiscard]] const std::vector<TimeSample>& offered() const
    {
        return offered_;
    }

private:
    std::vector<TimeSample> offered_;
};

// uses-cert: stamp GOLD 33F0-A76C-0648-DF11
TEST(TimeSync, OffersNothingWithoutSamples)
{
    RefusingSink sink;
    svc::TimeSync{{}, sink}.step();
    const FakeTimeSource silent;
    const std::array<const ITimeSource*, 1> sources{&silent};
    svc::TimeSync{sources, sink}.step();
    EXPECT_TRUE(sink.offered().empty());
}

// uses-cert: stamp GOLD D8A2-A6C4-3AC1-FDB5
TEST(TimeSync, OffersEveryLatestSampleInTheOrderOfTheList)
{
    RefusingSink sink;
    FakeTimeSource network;
    FakeTimeSource dab;
    network.set(sampleOf(TimeSource::Network, kTakenAtMs));
    dab.set(sampleOf(TimeSource::Dab, kLaterMs));
    const std::array<const ITimeSource*, 2> sources{&network, &dab};
    svc::TimeSync{sources, sink}.step();
    const std::vector<TimeSample> expected{
        sampleOf(TimeSource::Network, kTakenAtMs),
        sampleOf(TimeSource::Dab, kLaterMs)};
    EXPECT_EQ(sink.offered(), expected);
}

// uses-cert: stamp GOLD 7DA5-4141-C704-69E0
TEST(TimeSync, LetsTheAgeGrowWhenTheSampleIsTheSame)
{
    svc::Clock clock;
    FakeTimeSource network;
    network.set(sampleOf(TimeSource::Network, kTakenAtMs));
    const std::array<const ITimeSource*, 1> sources{&network};
    svc::TimeSync sync{sources, clock};
    sync.step();
    sync.step();
    EXPECT_EQ(clock.status(atMs(kExpiryMs)).age,
              core::Delay<core::s>{kExpirySeconds});
}

}  // namespace
