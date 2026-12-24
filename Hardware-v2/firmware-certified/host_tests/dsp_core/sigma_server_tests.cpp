// uses-cert: stamp-file GOLD 23F8-0F8B-657D-EA7A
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
// uses-cert: stamp GOLD 9E70-FB3F-39C4-8422
struct Script {
    std::deque<Frame> incoming;
    std::vector<Frame> sent;
    std::size_t closes = 0;
};

/// A client that sends its script and then ends the connection.
// uses-cert: stamp GOLD 4EB3-906B-00BC-FC96
class FakeConnection final : public ISigmaConnection {
public:
    // uses-cert: stamp GOLD 6CC9-27E4-0064-6E57
    explicit FakeConnection(Script& script) : script_(script) {}

    // uses-cert: stamp GOLD 70A0-33F0-1CDA-7C97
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

    // uses-cert: stamp GOLD FB20-3073-AB7A-4B3E
    std::expected<void, SocketError> send(
        std::span<const std::uint8_t> bytes) override
    {
        script_.sent.push_back(frameOf(bytes));
        return {};
    }

    // uses-cert: stamp GOLD 15A3-2A32-19B5-1554
    void close() override { ++script_.closes; }

private:
    Script& script_;
};

/// A listener that offers the clients a test queued.
// uses-cert: stamp GOLD B21B-21B1-C928-11F3
class FakeListener final : public ISigmaListener {
public:
    // uses-cert: stamp GOLD C07E-3C4C-D382-041A
    std::expected<void, SocketError> open(TcpPort port) override
    {
        ++opens;
        opened = port;
        if (refusesToOpen) {
            return std::unexpected(SocketError::Listen);
        }
        return {};
    }

    // uses-cert: stamp GOLD AEA0-7734-190E-ABFC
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

    // uses-cert: stamp GOLD 1E0E-8225-28BF-49D0
    void close() override { ++closes; }

    std::deque<std::pair<Ipv4Address, Script*>> waiting;
    std::optional<TcpPort> opened;
    std::size_t opens = 0;
    std::size_t closes = 0;
    bool refusesToOpen = false;
    bool refusesToAccept = false;
};

/// The whole bridge on fakes, the DSP side in its own thread.
// uses-cert: stamp GOLD C832-A3AD-CCA1-064B
struct ServerRig : DspSideRig {
    SigmaConnectionLoop loop{exchange, control};
    FakeListener listener;
    SigmaServer server{listener, loop, control, kSigmaPort};
    Script script;

    /// Serves one client that sends these chunks.
    // uses-cert: stamp GOLD B11B-4E1B-F48A-0584
    void serve(std::deque<Frame> chunks, Ipv4Address from = kBridgePeer)
    {
        script.incoming = std::move(chunks);
        listener.waiting.emplace_back(from, &script);
        const DspThread dsp{tick};
        server.runOnce();
    }
};

// uses-cert: stamp GOLD A79F-9776-1E70-BE06
TEST(SigmaServer, OpensNoSocketWhileTheBridgeIsClosed)
{
    ServerRig rig;
    rig.server.runOnce();
    EXPECT_EQ(rig.listener.opens, 0);
    EXPECT_EQ(rig.listener.closes, 0);
}

// uses-cert: stamp GOLD E60D-F4CC-8AA9-560C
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

// uses-cert: stamp GOLD A6A1-2A68-F466-0D87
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

// uses-cert: stamp GOLD 6972-F7B1-A578-F345
TEST(SigmaServer, ClosesAnyOtherPeerUnheard)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.serve({frameOf(kSigmaWriteFrame)}, kOtherPeer);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.script.closes, 1);
}

// uses-cert: stamp GOLD 6EA7-B0CB-D65E-0DD6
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

// uses-cert: stamp GOLD CCF8-96CB-C313-15F7
TEST(SigmaServer, AnswersARefusedReadAndGoesOn)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.serve({readFrame(kSigmaHoleAddress, kSigmaOneWord),
               frameOf(kSigmaReadFrame)});
    EXPECT_EQ(rig.script.sent.size(), kTwoAnswers);
}

// uses-cert: stamp GOLD A349-43A4-3EAD-EABA
TEST(SigmaServer, DropsAClientThatSpeaksAnotherProtocol)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.serve({{kSigmaUnknownCommand}, frameOf(kSigmaWriteFrame)});
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.script.incoming.size(), 1);
}

// uses-cert: stamp GOLD 3451-ED5F-A816-F590
TEST(SigmaServer, ClosesTheBridgeWhenItCannotListen)
{
    ServerRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.listener.refusesToOpen = true;
    rig.server.runOnce();
    EXPECT_EQ(rig.control.status().closed, BridgeCloseReason::ListenFailed);
    EXPECT_EQ(rig.listener.closes, 0);
}

// uses-cert: stamp GOLD AB29-8CFC-9979-7DAB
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
