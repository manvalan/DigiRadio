// uses-cert: stamp-file GOLD 380E-B803-412F-D8B0
/// @file
/// Tests of the socket adapters over the loopback interface.

#include <gtest/gtest.h>

#include <array>
#include <thread>
#include <utility>

#include "bridge_fakes.hpp"
#include "dsp/sigma_connection_loop.hpp"
#include "dsp/sigma_server.hpp"
#include "loopback_client.hpp"
#include "sigma_frames.hpp"
#include "sigma_shell/lwip_sigma_listener.hpp"
#include "sigma_test_constants.hpp"

namespace sigma_shell::test {
namespace {

using dsp::test::kLongWait;
using dsp::test::kShortWait;

/// A listener on a port the stack chose.
// uses-cert: stamp GOLD D8F2-D5B6-7A42-E1A7
struct Listening {
    // uses-cert: stamp GOLD AD9F-A550-91DB-DF49
    Listening()
    {
        EXPECT_TRUE(listener.open(dsp::TcpPort{0}).has_value());
        port = listener.boundPort().value();
    }

    /// The client that connected.
    // uses-cert: stamp GOLD 6D63-A92B-9EF7-5370
    dsp::SigmaPeer accepted()
    {
        auto peer = listener.accept(kLongWait);
        return std::move(peer.value().value());
    }

    LwipSigmaListener listener;
    dsp::TcpPort port{0};
};

// uses-cert: stamp GOLD 5C46-05A3-0A71-4D40
TEST(SocketHandle, HoldsNothingByDefaultAndMovesItsSocket)
{
    SocketHandle first{::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};
    SocketHandle second{std::move(first)};
    EXPECT_TRUE(second.isOpen());
    second = SocketHandle{};
    EXPECT_FALSE(second.isOpen());
    EXPECT_EQ(second.waitReadable(kShortWait), Readiness::Broken);
}

// uses-cert: stamp GOLD 09C3-D813-ECF7-77CF
TEST(SigmaListener, RefusesConnectionsOnceClosed)
{
    Listening rig;
    EXPECT_TRUE(LoopbackClient{rig.port}.connected());
    rig.listener.close();
    EXPECT_FALSE(rig.listener.boundPort().has_value());
    EXPECT_FALSE(LoopbackClient{rig.port}.connected());
    EXPECT_EQ(rig.listener.accept(kShortWait).error(),
              dsp::SocketError::Accept);
}

// uses-cert: stamp GOLD B39D-0BDA-7083-EA05
TEST(SigmaListener, GivesNothingWhileNobodyComes)
{
    Listening rig;
    const auto peer = rig.listener.accept(kShortWait);
    ASSERT_TRUE(peer.has_value());
    EXPECT_FALSE(peer->has_value());
}

// uses-cert: stamp GOLD 3E3F-3790-6D81-236C
TEST(SigmaListener, FailsOnAPortAlreadyTaken)
{
    Listening rig;
    LwipSigmaListener second;
    EXPECT_EQ(second.open(rig.port).error(), dsp::SocketError::Listen);
}

// uses-cert: stamp GOLD 1C0C-1F6B-0047-8B48
TEST(SigmaConnection, CarriesBytesBothWaysAndTellsTheEnd)
{
    Listening rig;
    LoopbackClient client{rig.port};
    const dsp::SigmaPeer peer = rig.accepted();
    EXPECT_EQ(peer.address, kLoopback);
    std::array<std::uint8_t, dsp::test::kSigmaHeaderSize> buffer{};
    EXPECT_EQ(peer.connection->receive(buffer, kShortWait).error(),
              dsp::SocketError::TimedOut);
    client.send(dsp::test::kSigmaReadFrame);
    EXPECT_EQ(peer.connection->receive(buffer, kLongWait).value(),
              dsp::ByteCount{buffer.size()});
    EXPECT_TRUE(peer.connection->send(buffer).has_value());
    EXPECT_EQ(client.receive(buffer.size()).size(), buffer.size());
    client.close();
    EXPECT_EQ(peer.connection->receive(buffer, kLongWait).error(),
              dsp::SocketError::Closed);
    peer.connection->close();
    EXPECT_FALSE(peer.connection->send(buffer).has_value());
}

/// The whole bridge over a real socket, the chip fake.
// uses-cert: stamp GOLD F14F-ACA3-78C0-245A
struct LiveRig : dsp::test::DspSideRig {
    dsp::SigmaConnectionLoop loop{exchange, control};
    LwipSigmaListener listener;
    dsp::SigmaServer server{listener, loop, control, dsp::TcpPort{0}};
};

// uses-cert: stamp GOLD D724-8956-F8EA-5E8D
TEST(SigmaBridgeOverSockets, AnswersAReadOfItsPeer)
{
    LiveRig rig;
    rig.bus.serve(dsp::test::kSigmaDataAddress,
                  dsp::test::frameOf(dsp::test::kUnityCellBytes));
    ASSERT_TRUE(rig.control.open(rig.command,
        {kLoopback, dsp::BridgeScope::Parameters}).has_value());
    rig.server.runOnce();
    const dsp::test::DspThread dsp{rig.tick};
    std::jthread network{[&rig] { rig.server.runOnce(); }};
    LoopbackClient client{rig.listener.boundPort().value()};
    client.send(dsp::test::kSigmaReadFrame);
    EXPECT_EQ(client.receive(dsp::test::kSigmaReadAnswer.size()),
              dsp::test::frameOf(dsp::test::kSigmaReadAnswer));
    client.close();
}

}  // namespace
}  // namespace sigma_shell::test
