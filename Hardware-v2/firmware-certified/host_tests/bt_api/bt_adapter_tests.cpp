// uses-cert: stamp-file GOLD 66E3-BECD-926D-A197
/// @file
/// The adapters of the API over the service and a fake module, on the
/// firmware V2.1.0 and V2.1.2.
#include <gtest/gtest.h>

#include <atomic>
#include <expected>
#include <functional>
#include <latch>
#include <thread>

#include "api/long_constants.hpp"
#include "bt_adapter_rig.hpp"
#include "bt_api/bt_api_constants.hpp"

namespace {

using api::PortFailure;
using api::SpeakerMemory;
using bt_api_test::Adapters;
using bt_api_test::Radio;
using bt_api_test::requestFor;
using bt_api_test::Speakers;

constexpr char kBose[] = "000C8A000001";
constexpr char kConnectLine[] = "AT+A2DPCONN=000C8A000001\r\n";

/// The meeting points of a connection held half way.
// uses-cert: stamp GOLD 7259-FE32-4121-D7CA
struct HeldConnection {
    /// The module was asked to connect.
    std::latch asked{1};
    /// The state was read: the module may go on.
    std::latch read{1};
    /// The task that connects has its answer.
    std::atomic<bool> done{false};
};

/// The task of the module: ticks until it is asked to connect, answers
/// nothing until the state was read, then ticks until the order ends.
// uses-cert: stamp GOLD 68C7-3791-3F4A-3BAF
void holdsTheConnection(Radio& radio, HeldConnection& held)
{
    while (!held.done.load() && radio.written(kConnectLine) == 0) {
        radio.turn();
    }
    held.asked.count_down();
    held.read.wait();
    while (radio.jobs().activity() == bt1058::BtJobActivity::Connect) {
        radio.turn();
    }
}

/// Whether the state says that a connection is in progress.
// uses-cert: stamp GOLD 123C-8BEF-FD74-F377
bool saysConnecting(const bt_api::BtStateAdapter& state)
{
    const auto view = state.status();
    return view && view->job == api::BtJobView::Connect &&
           view->a2dp == bt1058::A2dpState::Connecting;
}

// uses-cert: stamp GOLD F735-AEF6-BE54-92C1
class BtAdapterTest
    : public ::testing::TestWithParam<bt1058_test::Firmware (*)()> {
protected:
    Radio radio_{GetParam()()};
    Adapters adapters_{radio_};
    Speakers speakers_{adapters_};

    // uses-cert: stamp GOLD 6E6E-008B-370A-F583
    auto connect(SpeakerMemory memory)
    {
        return speakers_.discovery.connect(requestFor(kBose, memory),
                                           api::kBtConnectDeadline);
    }
};

// uses-cert: stamp GOLD 3B46-9B5F-2D99-1FA3
TEST_P(BtAdapterTest, AnAddressNeverSeenConnectsWithoutASearch)
{
    EXPECT_TRUE(connect(SpeakerMemory::Keep).has_value());
    EXPECT_EQ(radio_.written(kConnectLine), 1);
    EXPECT_EQ(radio_.written("AT+SCAN=1\r\n"), 0);
    EXPECT_TRUE(speakers_.store.address().has_value());
    EXPECT_LE(adapters_.delay.longest, bt_api::kClientStep);
}

// uses-cert: stamp GOLD 5344-3522-A74F-B932
TEST_P(BtAdapterTest, ForgetDoesNotSaveAndASpeakerThatStaysMuteIsNotSaved)
{
    EXPECT_TRUE(connect(SpeakerMemory::Forget).has_value());
    EXPECT_FALSE(speakers_.store.address().has_value());
    radio_.module.speaker = bt_api_test::Speaker::Silent;
    const auto failed = connect(SpeakerMemory::Keep);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), PortFailure::Timeout);
    EXPECT_FALSE(speakers_.store.address().has_value());
}

// uses-cert: stamp GOLD FD9E-1AA6-82CB-7822
TEST_P(BtAdapterTest, TheSearchTellsTheSpeakers)
{
    const auto found = speakers_.discovery.scan(
        api::BtScanDuration::standard(), bt_api::kScanWaitMax);
    ASSERT_TRUE(found.has_value());
    ASSERT_EQ(found->size(), 2U);
    EXPECT_EQ(found->front().device.name.text(), "EDIFIER R1280DBs");
    EXPECT_EQ(found->back().device.index.value(), 1);
}

// uses-cert: stamp GOLD 4D6E-B730-327B-AB6D
TEST_P(BtAdapterTest, ReconnectUsesTheSavedSpeaker)
{
    const auto none = speakers_.discovery.reconnect(api::kBtConnectDeadline);
    ASSERT_FALSE(none.has_value());
    EXPECT_EQ(none.error(), PortFailure::NotFound);
    ASSERT_TRUE(speakers_.saved
                    .save({*bt1058::parseBtMac(kBose),
                           *api::BtPeerName::make("Bose")})
                    .has_value());
    EXPECT_TRUE(speakers_.discovery.reconnect(api::kBtConnectDeadline)
                    .has_value());
    EXPECT_EQ((*speakers_.saved.saved())->name.text(), "Bose");
}

// uses-cert: stamp GOLD DC49-4B48-F7B7-2F71
TEST_P(BtAdapterTest, DisconnectDropsAndTheStateFollows)
{
    ASSERT_TRUE(connect(SpeakerMemory::Keep).has_value());
    EXPECT_EQ(adapters_.state.status()->a2dp, bt1058::A2dpState::Streaming);
    EXPECT_TRUE(adapters_.control.disconnect().has_value());
    radio_.run(bt1058_test::kSettleSteps);
    EXPECT_EQ(adapters_.state.status()->a2dp, bt1058::A2dpState::Standby);
}

// uses-cert: stamp GOLD 8BFE-4B57-D6B3-1FDA
TEST_P(BtAdapterTest, ForgettingRemovesThePairingAndSaysIt)
{
    ASSERT_TRUE(connect(SpeakerMemory::Keep).has_value());
    const auto cleared = speakers_.saved.clear();
    ASSERT_TRUE(cleared.has_value());
    EXPECT_EQ(*cleared, api::BtUnpairing::Confirmed);
    EXPECT_TRUE(radio_.module.paired.empty());
    EXPECT_FALSE(speakers_.store.address().has_value());
    EXPECT_EQ(radio_.written("AT+PLIST=0\r\n"), 0);
}

// uses-cert: stamp GOLD EEEE-8F8F-6354-789A
TEST_P(BtAdapterTest, WithTheSupplyOffNothingIsSentAndItIsSaid)
{
    radio_.board().analog.state = bt1058::AnalogState::Off;
    radio_.run(1);
    const auto lines = radio_.written("AT+A2DPDISC\r\n");
    const auto failed = connect(SpeakerMemory::Keep);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), PortFailure::AnalogOff);
    EXPECT_EQ(adapters_.control.disconnect().error(), PortFailure::AnalogOff);
    EXPECT_EQ(radio_.written("AT+A2DPDISC\r\n"), lines);
    const auto cleared = speakers_.saved.clear();
    ASSERT_TRUE(cleared.has_value());
    EXPECT_EQ(*cleared, api::BtUnpairing::NotConfirmed);
}

// uses-cert: stamp GOLD 483D-A272-0112-FFEB
TEST_P(BtAdapterTest, PairingStartIsTheOnlyOtherCommand)
{
    EXPECT_TRUE(
        adapters_.control.pairing(api::PairingRequest::Start).has_value());
    radio_.run(bt1058_test::kSettleSteps);
    EXPECT_EQ(adapters_.state.status()->pairing, api::PairingState::Open);
    EXPECT_EQ(adapters_.control.pairing(api::PairingRequest::Stop).error(),
              PortFailure::NotAvailable);
    EXPECT_EQ(adapters_.state.codec().error(), PortFailure::NotAvailable);
    EXPECT_EQ(adapters_.state.paired().error(), PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD B39C-BAD0-DADE-EADE
TEST_P(BtAdapterTest, TheDeadlineOfThePortEndsTheWait)
{
    radio_.module.speaker = bt_api_test::Speaker::Silent;
    const auto failed = speakers_.discovery.connect(
        requestFor(kBose, SpeakerMemory::Keep), bt_api::kClientStep);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), PortFailure::Timeout);
    radio_.run(bt1058_test::kSettleSteps);
    EXPECT_EQ(radio_.jobs().activity(), bt1058::BtJobActivity::None);
}

// uses-cert: stamp GOLD 95C9-53AD-DFF6-C60A
TEST_P(BtAdapterTest, DuringASlowConnectionTheStatusAnswersFromAnotherTask)
{
    Adapters slow{radio_, bt_api_test::Waits::Yield};
    Speakers own{slow};
    HeldConnection held;
    std::expected<void, PortFailure> connected;
    std::thread worker([&own, &held, &connected] {
        connected = own.discovery.connect(
            requestFor(kBose, SpeakerMemory::Keep), api::kBtConnectDeadline);
        held.done.store(true);
    });
    std::thread module(holdsTheConnection, std::ref(radio_), std::ref(held));
    held.asked.wait();
    EXPECT_TRUE(saysConnecting(slow.state));
    EXPECT_FALSE(held.done.load());
    held.read.count_down();
    worker.join();
    module.join();
    EXPECT_TRUE(connected.has_value());
}

INSTANTIATE_TEST_SUITE_P(Firmwares, BtAdapterTest,
                         ::testing::Values(&bt1058_test::v210,
                                           &bt1058_test::v212));

}  // namespace
