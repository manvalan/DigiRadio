// uses-cert: stamp-file GOLD B609-44EB-ED51-42B0
/// @file
/// Tests of the hand over between the network task and the DSP task.

#include <gtest/gtest.h>

#include <thread>

#include "bridge_fakes.hpp"

namespace dsp::test {
namespace {

/// A request to read one word.
// uses-cert: stamp GOLD F14D-050E-5708-F340
SigmaRequest aRead()
{
    return SigmaRead{0, 0, 1};
}

/// The network task asking, with its answer once joined.
// uses-cert: stamp GOLD BEDD-3DDC-2A7F-A8AE
struct Asker {
    BridgeExchange& exchange;
    std::expected<BridgeReply, DspError> answer =
        std::unexpected(DspError::Busy);
    std::jthread thread{
        [this] { answer = exchange.exchange(aRead(), kLongWait); }};
};

// uses-cert: stamp GOLD AB42-1321-E51B-9A89
TEST(BridgeExchange, CarriesARequestThereAndItsReplyBack)
{
    BridgeExchange exchange;
    Asker asker{exchange};
    EXPECT_TRUE(exchange.take(kLongWait).has_value());
    exchange.complete({{}, {1, 2}});
    asker.thread.join();
    ASSERT_TRUE(asker.answer.has_value());
    EXPECT_EQ(asker.answer->response.size(), 2);
}

// uses-cert: stamp GOLD F621-88FA-7B5C-66D8
TEST(BridgeExchange, AbandonWakesTheOneWhoWaits)
{
    BridgeExchange exchange;
    Asker asker{exchange};
    EXPECT_TRUE(exchange.take(kLongWait).has_value());
    exchange.abandon(DspError::Timeout);
    asker.thread.join();
    ASSERT_TRUE(asker.answer.has_value());
    EXPECT_EQ(asker.answer->outcome.error(), DspError::Timeout);
    EXPECT_TRUE(asker.answer->response.empty());
}

// uses-cert: stamp GOLD B250-CBCF-26FC-F158
TEST(BridgeExchange, NeverGivesOutARequestThatTimedOut)
{
    BridgeExchange exchange;
    EXPECT_EQ(exchange.exchange(aRead(), kShortWait).error(),
              DspError::Timeout);
    EXPECT_FALSE(exchange.take(kShortWait).has_value());
}

// uses-cert: stamp GOLD 49D7-D89D-ADE8-184A
TEST(BridgeExchange, IsBusyUntilATakenRequestIsAnswered)
{
    BridgeExchange exchange;
    std::jthread dsp{[&exchange] {
        EXPECT_TRUE(exchange.take(kLongWait).has_value());
    }};
    EXPECT_EQ(exchange.exchange(aRead(), kShortWait * 2).error(),
              DspError::OutcomeUnknown);
    dsp.join();
    EXPECT_EQ(exchange.exchange(aRead(), kShortWait).error(), DspError::Busy);
    exchange.complete({});
    EXPECT_EQ(exchange.exchange(aRead(), kShortWait).error(),
              DspError::Timeout);
}

}  // namespace
}  // namespace dsp::test
