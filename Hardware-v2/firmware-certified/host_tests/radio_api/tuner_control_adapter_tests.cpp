// uses-cert: stamp-file GOLD 90EE-4131-A34D-ADCF
/// @file
/// Host tests of the radio behind the tuner port.

#include <variant>

#include <gtest/gtest.h>

#include "fake_radio_command_queue.hpp"
#include "fake_radio_health_source.hpp"
#include "radio_api/tuner_control_adapter.hpp"
#include "radio_api_samples.hpp"

namespace {

using api::PortFailure;
using radio_api::QueueFailure;
using radio_api_test::Listed;
using radio_api_test::Submitted;
namespace command = radio::command;

/// The adapter over the fakes.
// uses-cert: stamp GOLD 6B76-A7CB-814B-E4EC
struct Rig {
    radio_api_test::FakeRadioCommandQueue queue;
    radio_test::FakeRadioHealthSource health;
    radio_api::TunerControlAdapter adapter{queue, health};
};

/// A command the radio refused.
// uses-cert: stamp GOLD 0019-6CB4-9149-1FDD
Submitted refused(radio::RadioError error)
{
    return radio::CommandStatus{std::unexpected(error), {}};
}

/// The list the radio holds.
// uses-cert: stamp GOLD 712D-87C5-D5FF-E05F
Listed held()
{
    return Listed{radio_api_test::sampleList()};
}

/// A tune request of the FM channel.
// uses-cert: stamp GOLD 8F5F-211E-613E-5D81
api::TuneRequest fmRequest(std::uint32_t khz = radio_api_test::kFmKhz)
{
    return {.band = api::TunerBand::Fm, .frequencyKhz = khz};
}

/// A tune request of a DAB index.
// uses-cert: stamp GOLD D113-436A-2AF2-89E6
api::TuneRequest dabRequest(std::uint8_t index = radio_api_test::kDabIndex)
{
    return {.band = api::TunerBand::Dab, .freqIndex = index};
}

/// The sample service.
constexpr api::PlayRequest kPlay{radio_api_test::kServiceId,
                                 radio_api_test::kComponentId};

/// Every request waited for the time the port allows.
// uses-cert: stamp GOLD DCA3-7C8B-6C5C-21B4
void expectPortTimeouts(const Rig& rig, std::size_t requests)
{
    EXPECT_EQ(rig.queue.timeouts, std::vector<std::uint32_t>(
                                      requests, api::kPortReplyTimeoutMs));
}

// uses-cert: stamp GOLD 6A3B-9D3D-DDE2-5F9A
TEST(TunerControlAdapter, readsTheStatusWithoutTheQueue)
{
    Rig rig;
    rig.health.value.analog = true;
    rig.health.value.chip = {radio::RadioBand::Dab, true, 0};
    const api::ITunerControl& port = rig.adapter;
    const auto status = port.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_TRUE(status->booted);
    EXPECT_EQ(status->band, api::TunerBand::Dab);
    expectPortTimeouts(rig, 0);
}

// uses-cert: stamp GOLD 6944-8F88-DCD9-CDB5
TEST(TunerControlAdapter, tunesFmAndAnswersTheStateAfterIt)
{
    Rig rig;
    radio::RadioHealth after{};
    after.analog = true;
    after.chip = {radio::RadioBand::Fm, true, 0};
    rig.queue.answers = {radio::CommandStatus{{}, after}};
    const auto status = rig.adapter.tune(fmRequest());
    ASSERT_TRUE(status.has_value());
    EXPECT_TRUE(status->booted);
    const auto& sent = std::get<command::TuneFm>(rig.queue.commands.at(0));
    EXPECT_EQ(sent.frequency.kHz(), radio_api_test::kFmKhz);
    expectPortTimeouts(rig, 1);
}

// uses-cert: stamp GOLD 6673-35D0-BF6B-05A5
TEST(TunerControlAdapter, tunesDab)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.tune(dabRequest()).has_value());
    const auto& sent = std::get<command::TuneDab>(rig.queue.commands.at(0));
    EXPECT_EQ(sent.channel.index(), radio_api_test::kDabIndex);
    expectPortTimeouts(rig, 1);
}

// uses-cert: stamp GOLD A64E-AED1-F29E-42B5
TEST(TunerControlAdapter, rejectsATuneOutsideThePlan)
{
    Rig rig;
    const auto fm = rig.adapter.tune(fmRequest(radio_api_test::kBadFmKhz));
    const auto dab =
        rig.adapter.tune(dabRequest(radio_api_test::kBadDabIndex));
    EXPECT_EQ(fm.error(), PortFailure::Rejected);
    EXPECT_EQ(dab.error(), PortFailure::Rejected);
    expectPortTimeouts(rig, 0);
}

// uses-cert: stamp GOLD CC56-3506-52E5-28D6
TEST(TunerControlAdapter, answersTheFailureOfATune)
{
    Rig rig;
    rig.queue.answers = {refused(radio::RadioError::AnalogOff),
                         std::unexpected(QueueFailure::Timeout),
                         std::unexpected(QueueFailure::Full)};
    EXPECT_EQ(rig.adapter.tune(fmRequest()).error(), PortFailure::AnalogOff);
    EXPECT_EQ(rig.adapter.tune(fmRequest()).error(), PortFailure::Timeout);
    EXPECT_EQ(rig.adapter.tune(fmRequest()).error(),
              PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 8959-8B13-C68C-DC26
TEST(TunerControlAdapter, playsFromTheHeldList)
{
    Rig rig;
    rig.queue.lists = {held()};
    ASSERT_TRUE(rig.adapter.play(kPlay).has_value());
    ASSERT_EQ(rig.queue.commands.size(), 1);
    const auto& sent =
        std::get<command::StartService>(rig.queue.commands[0]);
    EXPECT_EQ(sent.service.serviceId, radio_api_test::kServiceId);
    EXPECT_EQ(sent.service.componentId, radio_api_test::kComponentId);
    expectPortTimeouts(rig, 2);
}

// uses-cert: stamp GOLD 77EA-4221-29BC-840D
TEST(TunerControlAdapter, loadsTheListBeforePlayingWithoutOne)
{
    Rig rig;
    rig.queue.lists = {Listed{std::nullopt}, held()};
    ASSERT_TRUE(rig.adapter.play(kPlay).has_value());
    ASSERT_EQ(rig.queue.commands.size(), 2);
    EXPECT_TRUE(std::holds_alternative<command::LoadServices>(
        rig.queue.commands[0]));
    EXPECT_TRUE(std::holds_alternative<command::StartService>(
        rig.queue.commands[1]));
    expectPortTimeouts(rig, radio_api_test::kPlayAfterLoadRequests);
}

// uses-cert: stamp GOLD AD1D-BA58-C62B-8AC3
TEST(TunerControlAdapter, answersAServiceThatIsNotListed)
{
    Rig rig;
    rig.queue.lists = {held()};
    rig.queue.answers = {refused(radio::RadioError::UnknownService)};
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::NotFound);
}

// uses-cert: stamp GOLD 279B-3718-9A82-89DD
TEST(TunerControlAdapter, doesNotPlayWhenTheListCannotBeRead)
{
    Rig rig;
    rig.queue.lists = {std::unexpected(QueueFailure::Timeout)};
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::Timeout);
    EXPECT_TRUE(rig.queue.commands.empty());
    rig.queue.answers = {refused(radio::RadioError::NotBooted)};
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::NotBooted);
    EXPECT_EQ(rig.queue.commands.size(), 1);
}

// uses-cert: stamp GOLD D403-E60F-99FF-B454
TEST(TunerControlAdapter, answersAFailureAfterTheLoad)
{
    Rig rig;
    rig.queue.lists = {Listed{std::nullopt},
                       std::unexpected(QueueFailure::Full)};
    EXPECT_EQ(rig.adapter.services().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 95F9-86BA-08F4-6B81
TEST(TunerControlAdapter, isUnavailableWhenTheLoadedListIsGone)
{
    Rig rig;
    EXPECT_EQ(rig.adapter.services().error(), PortFailure::Unavailable);
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 2A30-4798-DD68-A75F
TEST(TunerControlAdapter, listsTheHeldServices)
{
    Rig rig;
    rig.queue.lists = {held()};
    const api::ITunerControl& port = rig.adapter;
    const auto services = port.services();
    ASSERT_TRUE(services.has_value());
    ASSERT_EQ(services->size(), 1);
    EXPECT_EQ(services->front().label, radio_api_test::kLabel);
    EXPECT_TRUE(rig.queue.commands.empty());
    expectPortTimeouts(rig, 1);
}

// uses-cert: stamp GOLD DE71-CDBE-940F-6BC1
TEST(TunerControlAdapter, loadsAgainAListThatWasEmpty)
{
    Rig rig;
    rig.queue.lists = {Listed{radio::ServiceList{}},
                       Listed{radio::ServiceList{}}};
    const auto services = rig.adapter.services();
    ASSERT_TRUE(services.has_value());
    EXPECT_TRUE(services->empty());
    ASSERT_EQ(rig.queue.commands.size(), 1);
    EXPECT_TRUE(std::holds_alternative<command::LoadServices>(
        rig.queue.commands[0]));
    expectPortTimeouts(rig, radio_api_test::kLoadedListRequests);
}

// uses-cert: stamp GOLD 7572-7FA4-35E6-C8DD
TEST(TunerControlAdapter, cannotSeek)
{
    Rig rig;
    EXPECT_EQ(rig.adapter.seek(api::SeekDirection::Up).error(),
              PortFailure::Unavailable);
    expectPortTimeouts(rig, 0);
}

}  // namespace
