// uses-cert: stamp-file GOLD BFAD-9E2E-43E6-164E
/// @file
/// Tests of the hand over between the network task and the DSP task.

#include <gtest/gtest.h>

#include <thread>

#include "bridge_fakes.hpp"

namespace dsp::test {
namespace {

/// A request to read one word.
// uses-cert: stamp GOLD 3BCF-3641-55A7-4CB7
SigmaRequest aRead()
{
    return SigmaRead{0, 0, 1};
}

/// The network task asking, with its answer once joined.
// uses-cert: stamp GOLD B5D2-FE38-7DB0-D7DC
struct Asker {
    BridgeExchange& exchange;
    std::expected<BridgeReply, DspError> answer =
        std::unexpected(DspError::Busy);
    std::jthread thread{
        [this] { answer = exchange.exchange(aRead(), kLongWait); }};
};

// uses-cert: stamp GOLD 814E-F03D-9285-78E3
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

// uses-cert: stamp GOLD E153-E4A9-99E6-CE2E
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

// uses-cert: stamp GOLD 264B-6FD6-4DF3-5B65
TEST(BridgeExchange, NeverGivesOutARequestThatTimedOut)
{
    BridgeExchange exchange;
    EXPECT_EQ(exchange.exchange(aRead(), kShortWait).error(),
              DspError::Timeout);
    EXPECT_FALSE(exchange.take(kShortWait).has_value());
}

// uses-cert: stamp GOLD 28A6-8B89-87E1-05FE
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
