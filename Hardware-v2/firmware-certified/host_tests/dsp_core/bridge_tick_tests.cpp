// uses-cert: stamp-file GOLD 6243-DF0A-1E87-08D6
/// @file
/// Tests of the DSP side of the bridge.

#include <gtest/gtest.h>

#include <thread>

#include "bridge_fakes.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// A write of one word of data memory.
// uses-cert: stamp GOLD 3F2E-866A-A41C-4342
SigmaRequest aWrite()
{
    return SigmaWrite{kSigmaDataAddress, 0, SigmaWriteMode::Block,
        std::vector<std::uint8_t>(kSigmaOneWord)};
}

/// Queues the write from another task, lets `before` change the world and
/// serves it; returns the outcome the network task got.
// uses-cert: stamp GOLD C7BA-0EE3-5B74-9705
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
// uses-cert: stamp GOLD 8C6C-5B83-DED6-E599
struct ConnectedRig : DspSideRig {
    // uses-cert: stamp GOLD C42E-C278-70EE-11EC
    ConnectedRig()
    {
        EXPECT_TRUE(open().has_value());
        EXPECT_TRUE(control.connect(kBridgePeer).has_value());
    }
};

// uses-cert: stamp GOLD A9A7-5581-C23A-EABA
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

// uses-cert: stamp GOLD 8840-09EF-B23D-9F2A
TEST(BridgeTick, RefusesAQueuedRequestOnceTheBridgeMustClose)
{
    ConnectedRig rig;
    EXPECT_EQ(served(rig, [&rig] { rig.guards.update = true; }).error(),
              DspError::Timeout);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.control.status().closed,
              BridgeCloseReason::UpdateStarted);
}

// uses-cert: stamp GOLD 0B73-6ED1-F886-E175
TEST(BridgeTick, RefusesAQueuedRequestOnceTheSupplyIsGone)
{
    ConnectedRig rig;
    EXPECT_FALSE(served(rig, [&rig] { rig.power.switchOff(); }));
    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD 11ED-2489-5898-B2D0
TEST(BridgeTick, ClosesAnIdleBridgeWithNoRequest)
{
    ConnectedRig rig;
    rig.clock.advance(kAlmostIdle + kLastMoment);
    rig.tick.serveFor(kShortWait);
    EXPECT_EQ(rig.control.status().closed, BridgeCloseReason::Idle);
}

}  // namespace
}  // namespace dsp::test
