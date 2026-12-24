// uses-cert: stamp-file GOLD D6C5-E3F9-AA54-3AF7
/// @file
/// Tests of the DSP side of the bridge.

#include <gtest/gtest.h>

#include <thread>

#include "bridge_fakes.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// A write of one word of data memory.
// uses-cert: stamp GOLD 1AB2-CC70-F28F-23AF
SigmaRequest aWrite()
{
    return SigmaWrite{kSigmaDataAddress, 0, SigmaWriteMode::Block,
        std::vector<std::uint8_t>(kSigmaOneWord)};
}

/// Queues the write from another task, lets `before` change the world and
/// serves it; returns the outcome the network task got.
// uses-cert: stamp GOLD 0574-7AAB-5AA9-E6CA
std::expected<void, DspError> served(
    DspSideRig& rig, const std::function<void()>& before)
{
    std::expected<BridgeReply, DspError> reply =
        std::unexpected(DspError::Busy);
    std::jthread network{[&] {
        reply = rig.exchange.exchange(aWrite(), kLongWait);
    }};
    before();
    rig.tick.serveFor(kLongWait);
    network.join();
    return reply ? reply->outcome
                 : std::expected<void, DspError>{
                       std::unexpected(reply.error())};
}

/// A bridge with its client connected.
// uses-cert: stamp GOLD 3424-B658-28D4-D3C8
struct ConnectedRig : DspSideRig {
    // uses-cert: stamp GOLD A9B1-71F0-7E22-5497
    ConnectedRig()
    {
        EXPECT_TRUE(open().has_value());
        EXPECT_TRUE(control.connect(kBridgePeer).has_value());
    }
};

// uses-cert: stamp GOLD 205D-4B65-64FB-BECF
TEST(BridgeTick, CarriesOutARequestAndCountsItAsActivity)
{
    ConnectedRig rig;
    rig.clock.advance(kAlmostIdle);
    EXPECT_TRUE(served(rig, [] {}).has_value());
    EXPECT_EQ(rig.bus.writes().size(), 1);
    rig.clock.advance(kAlmostIdle);
    rig.control.supervise();
    EXPECT_EQ(rig.control.status().state, BridgeState::Connected);
}

// uses-cert: stamp GOLD 9451-B3A9-FFFF-EDA5
TEST(BridgeTick, RefusesAQueuedRequestOnceTheBridgeMustClose)
{
    ConnectedRig rig;
    EXPECT_EQ(served(rig, [&rig] { rig.guards.update = true; }).error(),
              DspError::Timeout);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.control.status().closed,
              BridgeCloseReason::UpdateStarted);
}

// uses-cert: stamp GOLD 7905-51BF-E0C3-AED9
TEST(BridgeTick, RefusesAQueuedRequestOnceTheSupplyIsGone)
{
    ConnectedRig rig;
    EXPECT_FALSE(served(rig, [&rig] { rig.power.switchOff(); }));
    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD DB5D-EE0A-E9E3-8B5D
TEST(BridgeTick, ClosesAnIdleBridgeWithNoRequest)
{
    ConnectedRig rig;
    rig.clock.advance(kAlmostIdle + kLastMoment);
    rig.tick.serveFor(kShortWait);
    EXPECT_EQ(rig.control.status().closed, BridgeCloseReason::Idle);
}

}  // namespace
}  // namespace dsp::test
