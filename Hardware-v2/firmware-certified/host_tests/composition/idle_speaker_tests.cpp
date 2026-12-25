// uses-cert: stamp-file GOLD F513-FC7D-93AE-D510
/// @file
/// The border between the speaker port over the BT1058 and the idle
/// switch-off that reads it: the real keeper, with the rule enabled only
/// here, over the real service of a fake module.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "bt_api/speaker_listening_adapter.hpp"
#include "bt_service_rig.hpp"
#include "composition/idle_off_keeper.hpp"
#include "idle_test_constants.hpp"
#include "listen_rig.hpp"
#include "power/listening_constants.hpp"
#include "power/power_status_cell.hpp"
#include "svc/station_constants.hpp"

namespace {

using svc::SpeakerListening;
using Ms = core::Delay<core::ms>;
using namespace idle_test;

/// The keeper on battery over the radio playing and the speaker port.
// uses-cert: stamp GOLD AC86-09A9-1EC5-48A7
class IdleSpeakerTest : public bt1058_test::ServiceFixture {
protected:
    // uses-cert: stamp GOLD 3E8B-DDA5-CDED-E01B
    void SetUp() override
    {
        rig_.control.log = &rig_.log;
        power::PowerStatus battery{};
        battery.reading = power::ChargerReading{.status = {}};
        battery.reading->status.source = power::InputSource::None;
        supply_.onRound(battery, power::ChargeDecision{});
        ASSERT_TRUE(rig_.play(svc::TuneTarget{svc::kFmMin}));
        rig_.starter.tick(listen_test::kSettled);
    }

    /// The module says this line, and one tick reads it.
    // uses-cert: stamp GOLD 652A-8762-C767-1B5B
    void told(const std::string& line)
    {
        board_.log.incoming += line + "\r\n";
        step();
    }

    /// Rounds of the keeper for twice the idle delay.
    // uses-cert: stamp GOLD E24F-3310-3163-0E76
    void leaveItAlone()
    {
        for (Ms time = kRound; time <= power::kIdleOffDelay * 2;
             time = time + kRound) {
            const core::Instant<core::ms> now{time};
            rig_.quiet.tick(now);
            keeper_.tick(now);
        }
    }

    /// Switch-offs of the analog domain.
    // uses-cert: stamp GOLD 6F87-3E7F-E7D5-FC94
    [[nodiscard]] auto offs() const
    {
        return std::ranges::count(rig_.log, std::string{"off"});
    }

    bt1058_test::ModuleModel model_;
    bt_api::SpeakerListeningAdapter adapter_{listening_};
    listen_test::ListenRig rig_;
    power::PowerStatusCell supply_;
    composition_test::FakeOtaState update_;
    composition::IdleOffKeeper keeper_{
        {rig_.control, adapter_, rig_.ledger, supply_, rig_.domain.battery,
         update_, power::IdleOffRule::Enabled},
        rig_.quiet};
};

// uses-cert: stamp GOLD AB89-3867-EFE5-77A4
TEST_F(IdleSpeakerTest, AModuleNotReadyNeverCuts)
{
    reachWaiting();
    ASSERT_EQ(adapter_.state(), SpeakerListening::Unknown);
    leaveItAlone();

    EXPECT_EQ(offs(), 0);
}

// uses-cert: stamp GOLD 0722-4842-44EF-0B63
TEST_F(IdleSpeakerTest, AListeningSpeakerNeverCuts)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=4");
    ASSERT_EQ(adapter_.state(), SpeakerListening::Listening);
    leaveItAlone();

    EXPECT_EQ(offs(), 0);
}

// uses-cert: stamp GOLD B51C-2FE3-1625-E651
TEST_F(IdleSpeakerTest, NoSpeakerCuts)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=1");
    ASSERT_EQ(adapter_.state(), SpeakerListening::NoSpeaker);
    leaveItAlone();

    EXPECT_EQ(offs(), 1);
}

// uses-cert: stamp GOLD A21C-8EB1-CA10-CD3D
TEST_F(IdleSpeakerTest, ALinkedSpeakerWithoutAudioCuts)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=3");
    ASSERT_EQ(adapter_.state(), SpeakerListening::Linked);
    leaveItAlone();

    EXPECT_EQ(offs(), 1);
}

// uses-cert: stamp GOLD 2EB2-A10C-F6EE-D188
TEST_F(IdleSpeakerTest, APausedSpeakerCuts)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=4");
    told("+CTPAUSE");
    ASSERT_EQ(adapter_.state(), SpeakerListening::Paused);
    leaveItAlone();

    EXPECT_EQ(offs(), 1);
}

}  // namespace
