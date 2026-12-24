// uses-cert: stamp-file GOLD 5688-7541-675C-CCC3
/// @file
/// The contract of svc::ISpeakerListening at the border with the policy that
/// reads it: what the port gives when the module is not ready and when a
/// speaker is connected but paused.

#include <gtest/gtest.h>

#include <string>

#include "bt_api/speaker_listening_adapter.hpp"
#include "bt_service_rig.hpp"
#include "bt_test_constants.hpp"

namespace {

using svc::SpeakerListening;

/// The port over the real service.
// uses-cert: stamp GOLD 9129-8CBA-D572-D8F9
class SpeakerPortContractTest : public bt1058_test::ServiceFixture {
protected:
    /// The module says this line, and one tick reads it.
    // uses-cert: stamp GOLD BC62-4B71-87C2-4343
    void told(const std::string& line)
    {
        board_.log.incoming += line + "\r\n";
        step();
    }

    bt1058_test::ModuleModel model_;
    bt_api::SpeakerListeningAdapter adapter_{listening_};
    const svc::ISpeakerListening& port_ = adapter_;
};

/// Unknown is what a policy must not switch off for.
// uses-cert: stamp GOLD 5EB1-86C8-1687-73F3
TEST_F(SpeakerPortContractTest, AModuleNotReadyIsUnknown)
{
    EXPECT_EQ(port_.state(), SpeakerListening::Unknown);
    reachWaiting();
    EXPECT_EQ(port_.state(), SpeakerListening::Unknown);
}

/// A speaker that sends no event is never taken as paused, nor as gone.
// uses-cert: stamp GOLD BA4E-6109-B966-A688
TEST_F(SpeakerPortContractTest, ASpeakerThatSendsNoEventIsListening)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=4");
    EXPECT_EQ(port_.state(), SpeakerListening::Listening);
}

/// Connected without audio, or paused, is a known state with its instant: a
/// policy on battery can count the time from it.
// uses-cert: stamp GOLD 583A-3EFD-81E0-76B9
TEST_F(SpeakerPortContractTest, ALinkedSpeakerNotListeningSaysSoAndSince)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=3");
    EXPECT_EQ(port_.state(), SpeakerListening::Linked);
    EXPECT_EQ(port_.since(), bt1058_test::at(nowMs_));
    told("+A2DPSTAT=4");
    told("+CTPAUSE");
    const auto paused = bt1058_test::at(nowMs_);
    step();
    EXPECT_EQ(port_.state(), SpeakerListening::Paused);
    EXPECT_EQ(port_.since(), paused);
}

}  // namespace
