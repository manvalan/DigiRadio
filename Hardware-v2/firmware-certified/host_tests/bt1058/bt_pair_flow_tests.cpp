// uses-cert: stamp-file GOLD 7545-8D3B-FEE6-B33D
/// @file
/// Tests of the pairing window through the session and the service of the
/// BT1058: the closing of the start, the retries and the reset.
#include <gtest/gtest.h>

#include <cstdint>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_pairing_constants.hpp"
#include "bt_service_rig.hpp"
#include "bt_session_rig.hpp"

namespace {

using bt1058_test::at;
using bt1058::BtPairingState;
using bt1058::ModuleSignal;
using bt1058_test::kPairOff;
using bt1058_test::kPairOn;
using bt1058_test::kSettleSteps;
using bt1058_test::ModuleModel;
using bt1058_test::ServiceFixture;
using bt1058_test::SessionFixture;

// uses-cert: stamp GOLD EA39-5A87-C287-A847
TEST_F(SessionFixture, PairOffIsSentOnceAsSoonAsTheSettingsAreDone)
{
    settle();
    EXPECT_EQ(written_.back(), kPairOff);
    EXPECT_EQ(session_.features().pairing().state(), BtPairingState::Closed);
    ModuleModel model;
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(count(kPairOff), 1);
}

// uses-cert: stamp GOLD C630-569B-1072-07B7
TEST_F(SessionFixture, ThreeUnansweredPairOffsLoseTheModule)
{
    settle();
    session_.openPairing(at(nowMs_));
    ASSERT_EQ(write(), kPairOn);
    say("OK");
    session_.consumeSignal();
    tickAt(nowMs_ + bt1058::kBtPairWindowMs);
    for (std::uint32_t miss = 0; miss < bt1058::kBtPairAttempts; ++miss) {
        EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
        ASSERT_EQ(write(), kPairOff);
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    }
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Lost);
    EXPECT_NE(write(), kPairOff);
    tickAt(nowMs_, bt1058::BtPhase::NoAnswer);
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
    EXPECT_EQ(session_.features().pairing().state(), BtPairingState::Closed);
}

// uses-cert: stamp GOLD C2BD-0D84-4CD6-1BDF
TEST_F(ServiceFixture, AMutePairOffResetsTheModule)
{
    ModuleModel model;
    startWith(model, kSettleSteps);
    board_.pairRequest.requestOpen();
    converse(model, kSettleSteps);
    ASSERT_EQ(board_.link.pairing(), BtPairingState::Open);
    nowMs_ += bt1058::kBtPairWindowMs;
    const auto before = count(kPairOff);
    for (std::uint32_t done = 0; done < kSettleSteps; ++done) {
        step();
    }
    EXPECT_EQ(count(kPairOff) - before, bt1058::kBtPairAttempts);
    EXPECT_EQ(status(), boot::BtStatus::NoAnswer);
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Closed);
}

// uses-cert: stamp GOLD 9A4F-4206-C88B-E8F6
TEST_F(ServiceFixture, WithTheSupplyOffNothingIsSentAndTheWindowIsClosed)
{
    board_.analog.state = bt1058::AnalogState::Off;
    board_.pairRequest.requestOpen();
    for (std::uint32_t done = 0; done < kSettleSteps; ++done) {
        step();
        ASSERT_EQ(board_.link.pairing(), BtPairingState::Closed);
    }
    EXPECT_TRUE(board_.log.written.empty());
}

}  // namespace
