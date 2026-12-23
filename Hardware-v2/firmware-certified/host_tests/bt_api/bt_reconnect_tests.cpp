// uses-cert: stamp-file GOLD 2ED7-34B6-87E3-F69A
/// @file
/// The radio goes back to its speaker by itself, over the service and a fake
/// module.
#include <gtest/gtest.h>

#include "bt1058/bt_auto_reconnect.hpp"
#include "bt_adapter_rig.hpp"
#include "bt_api/bt_task_body.hpp"

namespace {

using bt_api_test::Radio;
using bt_api_test::Speaker;

constexpr char kConnect[] = "AT+A2DPCONN=000C8A000001\r\n";

// uses-cert: stamp GOLD B31C-DAF1-6586-6C0F
class BtReconnectTest : public ::testing::Test {
protected:
    Radio radio_{bt1058_test::v212()};
    boot_shell_test::FakeEspNvsApi nvs_;
    bt_api::BtSpeakerNvsStore store_{nvs_, boot_shell::kBluetoothNamespace};
    bt1058::BtAutoReconnect reconnect_{
        radio_.jobs(), store_, radio_.board().cell, radio_.board().link};
    bt_api::BtTaskBody body_{radio_.service(), reconnect_};

    // uses-cert: stamp GOLD 529D-3305-03F0-D5D8
    void save()
    {
        ASSERT_TRUE(store_
                        .write({*bt1058::parseBtMac("000C8A000001"), ""})
                        .has_value());
    }

    // uses-cert: stamp GOLD F6A5-BEC1-B215-B517
    void run(std::uint32_t turns)
    {
        for (std::uint32_t done = 0; done < turns; ++done) {
            radio_.turn(body_);
        }
    }

    // uses-cert: stamp GOLD 0419-55C6-A23C-1E29
    void cutPower()
    {
        radio_.board().analog.state = bt1058::AnalogState::Off;
        run(1);
        radio_.module.powerCut();
        radio_.board().analog.state = bt1058::AnalogState::On;
        run(2);
        radio_.say("+VER=1");
        run(bt1058_test::kSettleSteps);
    }
};

// uses-cert: stamp GOLD 5D70-BE04-3CD1-1131
TEST_F(BtReconnectTest, ConnectsTheSavedSpeakerOnceAfterReady)
{
    save();
    run(bt1058_test::kBeforeFirstTry);
    EXPECT_EQ(radio_.written(kConnect), 0);
    run(bt1058_test::kManySteps);
    EXPECT_EQ(radio_.written(kConnect), 1);
}

// uses-cert: stamp GOLD 2A78-70FC-DE54-BF47
TEST_F(BtReconnectTest, WithoutASavedSpeakerNothingIsSent)
{
    run(bt1058_test::kManySteps);
    EXPECT_EQ(radio_.written("AT+A2DPDISC\r\n"), 0);
}

// uses-cert: stamp GOLD 9487-5D9A-FE5A-8E19
TEST_F(BtReconnectTest, ASpeakerThatStaysMuteGetsThreeTries)
{
    save();
    radio_.module.speaker = Speaker::Silent;
    run(bt1058_test::kAllTriesSteps);
    EXPECT_EQ(radio_.written(kConnect), bt1058_test::kAutoTries);
}

// uses-cert: stamp GOLD 8E3C-6286-05FA-CF3B
TEST_F(BtReconnectTest, AUserWhoDisconnectedIsLeftAlone)
{
    save();
    bt1058::BtJobReceipt receipt =
        std::unexpected(bt1058::BtJobFailure::Busy);
    radio_.jobs().submit(bt1058::BtDisconnectOrder{},
                         bt1058::BtJobOrigin::User, receipt);
    run(bt1058_test::kManySteps);
    EXPECT_EQ(radio_.written(kConnect), 0);
}

// uses-cert: stamp GOLD 4D25-58C9-CB60-9AA9
TEST_F(BtReconnectTest, AModuleThatSaysFiveIsStreamingAndLeftAlone)
{
    save();
    radio_.module.playsAlready();
    run(bt1058_test::kManySteps);
    EXPECT_EQ(radio_.board().link.a2dp(), bt1058::A2dpState::Streaming);
    EXPECT_EQ(radio_.written(kConnect), 0);
}

// uses-cert: stamp GOLD DC58-2F1C-F01A-87FA
TEST_F(BtReconnectTest, APowerCutArmsItAgain)
{
    save();
    run(bt1058_test::kManySteps);
    ASSERT_EQ(radio_.written(kConnect), 1);
    cutPower();
    run(bt1058_test::kManySteps);
    EXPECT_EQ(radio_.written(kConnect), 2);
}

}  // namespace
