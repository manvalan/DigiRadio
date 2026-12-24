// uses-cert: stamp-file GOLD 2AB2-D73B-0D01-A566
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
// uses-cert: stamp GOLD 4E32-EB4F-6FE0-40F8
struct Listening {
    // uses-cert: stamp GOLD 8760-ED56-56E2-2F58
    Listening()
    {
        EXPECT_TRUE(listener.open(dsp::TcpPort{0}).has_value());
        port = listener.boundPort().value();
    }

    /// The client that connected.
    // uses-cert: stamp GOLD 00A9-FAD5-C395-B290
    dsp::SigmaPeer accepted()
    {
        auto peer = listener.accept(kLongWait);
        return std::move(peer.value().value());
    }

    LwipSigmaListener listener;
    dsp::TcpPort port{0};
};

// uses-cert: stamp GOLD C374-4B10-FA05-69C0
TEST(SocketHandle, HoldsNothingByDefaultAndMovesItsSocket)
{
    SocketHandle first{::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};
    SocketHandle second{std::move(first)};
    EXPECT_TRUE(second.isOpen());
    second = SocketHandle{};
    EXPECT_FALSE(second.isOpen());
    EXPECT_EQ(second.waitReadable(kShortWait), Readiness::Broken);
}

// uses-cert: stamp GOLD 8724-9259-A988-A063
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

// uses-cert: stamp GOLD 9D5F-539C-710C-632D
TEST(SigmaListener, GivesNothingWhileNobodyComes)
{
    Listening rig;
    const auto peer = rig.listener.accept(kShortWait);
    ASSERT_TRUE(peer.has_value());
    EXPECT_FALSE(peer->has_value());
}

// uses-cert: stamp GOLD 792A-AC85-0E40-0FBF
TEST(SigmaListener, FailsOnAPortAlreadyTaken)
{
    Listening rig;
    LwipSigmaListener second;
    EXPECT_EQ(second.open(rig.port).error(), dsp::SocketError::Listen);
}

// uses-cert: stamp GOLD 8A83-4988-E6F1-EB39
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
// uses-cert: stamp GOLD AA63-64A3-273E-3948
struct LiveRig : dsp::test::DspSideRig {
    dsp::SigmaConnectionLoop loop{exchange, control};
    LwipSigmaListener listener;
    dsp::SigmaServer server{listener, loop, control, dsp::TcpPort{0}};
};

// uses-cert: stamp GOLD 6961-8321-DA6D-DBF5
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
