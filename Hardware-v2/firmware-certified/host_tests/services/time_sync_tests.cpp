// uses-cert: stamp-file GOLD E2A0-1556-59C0-7508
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
// uses-cert: stamp GOLD 0210-A501-004A-32CD
class RefusingSink final : public svc::ITimeSink {
public:
    // uses-cert: stamp GOLD D984-3640-F1FB-2A8A
    std::expected<void, svc::SyncRefusal> offer(
        const TimeSample& sample) override
    {
        offered_.push_back(sample);
        return std::unexpected(svc::SyncRefusal::Outdated);
    }

    /// The samples, in the order of the offers.
    // uses-cert: stamp GOLD 3310-EBC4-681C-9FB1
    [[nodiscard]] const std::vector<TimeSample>& offered() const
    {
        return offered_;
    }

private:
    std::vector<TimeSample> offered_;
};

// uses-cert: stamp GOLD 7F83-5B3D-5EB2-74B2
TEST(TimeSync, OffersNothingWithoutSamples)
{
    RefusingSink sink;
    svc::TimeSync{{}, sink}.step();
    const FakeTimeSource silent;
    const std::array<const ITimeSource*, 1> sources{&silent};
    svc::TimeSync{sources, sink}.step();
    EXPECT_TRUE(sink.offered().empty());
}

// uses-cert: stamp GOLD BFFD-ED52-7D3E-6AB8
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

// uses-cert: stamp GOLD 7967-E4CE-3134-4E51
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
