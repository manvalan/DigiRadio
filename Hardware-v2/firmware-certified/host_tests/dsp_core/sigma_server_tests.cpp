// uses-cert: stamp-file GOLD 88A5-0B2E-27F2-5668
/// @file
/// Tests of the bridge from the socket ports to the fake chip.

#include <gtest/gtest.h>

#include <algorithm>
#include <deque>
#include <vector>

#include "bridge_fakes.hpp"
#include "dsp/bridge_constants.hpp"
#include "dsp/sigma_server.hpp"
#include "sigma_frames.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// What a client sends and receives; it outlives its connection.
// uses-cert: stamp GOLD FD91-2D7B-8319-D389
struct Script {
    std::deque<Frame> incoming;
    std::vector<Frame> sent;
    std::size_t closes = 0;
};

/// A client that sends its script and then ends the connection.
// uses-cert: stamp GOLD CA1B-BD29-AA51-CEBB
class FakeConnection final : public ISigmaConnection {
public:
    // uses-cert: stamp GOLD 3D5C-E831-C88D-2250
    explicit FakeConnection(Script& script) : script_(script) {}

    // uses-cert: stamp GOLD 45A6-3E19-795C-AC23
    std::expected<ByteCount, SocketError> receive(
        std::span<std::uint8_t> out, std::chrono::milliseconds) override
    {
        if (script_.incoming.empty()) {
            return std::unexpected(SocketError::Closed);
        }
        const Frame chunk = std::move(script_.incoming.front());
        script_.incoming.pop_front();
        std::ranges::copy(chunk, out.begin());
        return ByteCount{chunk.size()};
    }

    // uses-cert: stamp GOLD 711E-FF48-59E1-25C3
    std::expected<void, SocketError> send(
        std::span<const std::uint8_t> bytes) override
    {
        script_.sent.push_back(frameOf(bytes));
        return {};
    }

    // uses-cert: stamp GOLD AD0E-1100-27DC-EC98
    void close() override { ++script_.closes; }

private:
    Script& script_;
};

/// A listener that offers the clients a test queued.
// uses-cert: stamp GOLD 529D-EF6B-6032-8146
class FakeListener final : public ISigmaListener {
public:
    // uses-cert: stamp GOLD 619C-44E6-200B-D688
    std::expected<void, SocketError> open(TcpPort port) override
    {
        ++opens;
        opened = port;
        if (refusesToOpen) {
            return std::unexpected(SocketError::Listen);
        }
        return {};
    }

    // uses-cert: stamp GOLD 0EF2-BD58-307B-352F
    std::expected<std::optional<SigmaPeer>, SocketError> accept(
        std::chrono::milliseconds) override
    {
        if (refusesToAccept) {
            return std::unexpected(SocketError::Accept);
        }
        if (waiting.empty()) {
            return std::nullopt;
        }
        auto [address, script] = waiting.front();
        waiting.pop_front();
        return SigmaPeer{
            address, std::make_unique<FakeConnection>(*script)};
    }

    // uses-cert: stamp GOLD 3DA2-5082-19A1-B962
    void close() override { ++closes; }

    std::deque<std::pair<Ipv4Address, Script*>> waiting;
    std::optional<TcpPort> opened;
    std::size_t opens = 0;
    std::size_t closes = 0;
    bool refusesToOpen = false;
    bool refusesToAccept = false;
};

/// The whole bridge on fakes, the DSP side in its own thread.
// uses-cert: stamp GOLD E3D2-8179-ED26-3EBF
struct ServerRig : DspSideRig {
    SigmaConnectionLoop loop{exchange, control};
    FakeListener listener;
    SigmaServer server{listener, loop, control, kSigmaPort};
    Script script;

    /// Serves one client that sends these chunks.
    // uses-cert: stamp GOLD 20FD-9DB0-2D8C-AF3A
    void serve(std::deque<Frame> chunks, Ipv4Address from = kBridgePeer)
    {
        script.incoming = std::move(chunks);
        listener.waiting.emplace_back(from, &script);
        const DspThread dsp{tick};
        server.runOnce();
    }
};

// uses-cert: stamp GOLD 2FD9-73E7-5552-C70B
TEST(SigmaServer, OpensNoSocketWhileTheBridgeIsClosed)
{
    ServerRig rig;
    rig.server.runOnce();
    EXPECT_EQ(rig.listener.opens, 0);
    EXPECT_EQ(rig.listener.closes, 0);
}

// uses-cert: stamp GOLD 1E9B-E3D0-2AA8-1810
TEST(SigmaServer, ListensOnThePortWhileOpenAndStopsAfter)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.server.runOnce();
    rig.server.runOnce();
    EXPECT_EQ(rig.listener.opens, 1);
    EXPECT_EQ(rig.listener.opened, kSigmaPort);
    rig.control.close(rig.command);
    rig.server.runOnce();
    rig.server.runOnce();
    EXPECT_EQ(rig.listener.closes, 1);
}

// uses-cert: stamp GOLD 7752-E1B1-D1D6-9081
TEST(SigmaServer, AnswersAClientWhoseBytesComeOneByOne)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.bus.serve(kSigmaDataAddress, frameOf(kUnityCellBytes));
    std::deque<Frame> chunks;
    for (const std::uint8_t byte : kSigmaReadFrame) {
        chunks.push_back({byte});
    }
    rig.serve(chunks);
    ASSERT_EQ(rig.script.sent.size(), 1);
    EXPECT_EQ(rig.script.sent.front(), frameOf(kSigmaReadAnswer));
    EXPECT_EQ(rig.control.status().state, BridgeState::Listening);
    EXPECT_EQ(rig.script.closes, 1);
}

// uses-cert: stamp GOLD AF18-0E8F-7CAE-ABE6
TEST(SigmaServer, ClosesAnyOtherPeerUnheard)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.serve({frameOf(kSigmaWriteFrame)}, kOtherPeer);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.script.closes, 1);
}

// uses-cert: stamp GOLD 0B12-4D03-657B-A36E
TEST(SigmaServer, DropsTheClientAtARefusedWriteAndKeepsListening)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.serve({writeFrame(kProgramFirstAddress, kSigmaOneWord),
               frameOf(kSigmaWriteFrame)});
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.script.incoming.size(), 1);
    EXPECT_EQ(rig.control.status().state, BridgeState::Listening);
}

// uses-cert: stamp GOLD F03B-158D-2132-1990
TEST(SigmaServer, AnswersARefusedReadAndGoesOn)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.serve({readFrame(kSigmaHoleAddress, kSigmaOneWord),
               frameOf(kSigmaReadFrame)});
    EXPECT_EQ(rig.script.sent.size(), kTwoAnswers);
}

// uses-cert: stamp GOLD C2F1-2241-0D24-4AAB
TEST(SigmaServer, DropsAClientThatSpeaksAnotherProtocol)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.serve({{kSigmaUnknownCommand}, frameOf(kSigmaWriteFrame)});
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.script.incoming.size(), 1);
}

// uses-cert: stamp GOLD 163A-EC81-8C45-9D88
TEST(SigmaServer, ClosesTheBridgeWhenItCannotListen)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.listener.refusesToOpen = true;
    rig.server.runOnce();
    EXPECT_EQ(rig.control.status().closed, BridgeCloseReason::ListenFailed);
    EXPECT_EQ(rig.listener.closes, 0);
}

// uses-cert: stamp GOLD 2600-F7B1-2BA2-9E8A
TEST(SigmaServer, ClosesTheBridgeWhenItCannotAccept)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.listener.refusesToAccept = true;
    rig.server.runOnce();
    EXPECT_EQ(rig.control.status().closed, BridgeCloseReason::ListenFailed);
    EXPECT_EQ(rig.listener.closes, 1);
}

}  // namespace
}  // namespace dsp::test
