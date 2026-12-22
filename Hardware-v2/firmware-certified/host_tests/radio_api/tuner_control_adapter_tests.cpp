// uses-cert: stamp-file GOLD 1E3A-69AB-15D8-344B
/// @file
/// Host tests of the radio behind the tuner port.

#include <variant>

#include <gtest/gtest.h>

#include "api/long_constants.hpp"
#include "fake_radio_command_queue.hpp"
#include "fake_radio_health_source.hpp"
#include "fake_radio_time.hpp"
#include "radio_api/reply_budget_constants.hpp"
#include "radio_api/tuner_control_adapter.hpp"
#include "radio_api_samples.hpp"

namespace {

using api::PortFailure;
using radio_api::QueueFailure;
using radio_api_test::Submitted;
namespace command = radio::command;

/// The adapter over the fakes.
// uses-cert: stamp GOLD 3FF6-CA26-79AA-698E
struct Rig {
    radio_api_test::FakeRadioCommandQueue queue;
    radio_test::FakeRadioHealthSource health;
    radio::ServiceListBox lists;
    radio_test::FakeRadioTime time;
    radio_api::TunerControlAdapter adapter{{queue, health, lists, time}};
};

/// A command the radio refused.
// uses-cert: stamp GOLD 0019-6CB4-9149-1FDD
Submitted refused(radio::RadioError error)
{
    return radio::CommandStatus{std::unexpected(error), {}};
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

/// Every request had the deadline of this budget, from time zero.
// uses-cert: stamp GOLD AB20-F8F0-A726-B4E4
void expectDeadlines(const Rig& rig, std::size_t requests,
                     radio::WaitMs budget)
{
    EXPECT_EQ(rig.queue.deadlines,
              std::vector<std::uint64_t>(requests, budget.count));
}

// uses-cert: stamp GOLD 3F90-B694-DA96-9055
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
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD 97D5-75DF-B35F-51FB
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
    expectDeadlines(rig, 1, radio_api::kTuneReplyBudget);
}

// uses-cert: stamp GOLD A02B-8D33-D672-86D4
TEST(TunerControlAdapter, tunesDab)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.tune(dabRequest()).has_value());
    const auto& sent = std::get<command::TuneDab>(rig.queue.commands.at(0));
    EXPECT_EQ(sent.channel.index(), radio_api_test::kDabIndex);
    expectDeadlines(rig, 1, radio_api::kTuneReplyBudget);
}

// uses-cert: stamp GOLD 902A-45F4-FA9E-806B
TEST(TunerControlAdapter, rejectsATuneOutsideThePlan)
{
    Rig rig;
    const auto fm = rig.adapter.tune(fmRequest(radio_api_test::kBadFmKhz));
    const auto dab =
        rig.adapter.tune(dabRequest(radio_api_test::kBadDabIndex));
    EXPECT_EQ(fm.error(), PortFailure::Rejected);
    EXPECT_EQ(dab.error(), PortFailure::Rejected);
    EXPECT_TRUE(rig.queue.commands.empty());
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

// uses-cert: stamp GOLD B1DE-244C-5387-B537
TEST(TunerControlAdapter, playsFromThePublishedList)
{
    Rig rig;
    rig.lists.publish(radio_api_test::sampleList());
    ASSERT_TRUE(rig.adapter.play(kPlay).has_value());
    ASSERT_EQ(rig.queue.commands.size(), 1);
    const auto& sent =
        std::get<command::StartService>(rig.queue.commands[0]);
    EXPECT_EQ(sent.service.serviceId, radio_api_test::kServiceId);
    EXPECT_EQ(sent.service.componentId, radio_api_test::kComponentId);
    expectDeadlines(rig, 1, radio_api::kPlayReplyBudget);
}

// uses-cert: stamp GOLD 15CC-4EF4-DEF1-0982
TEST(TunerControlAdapter, loadsTheListBeforePlayingWithinOneDeadline)
{
    Rig rig;
    rig.lists.publish(radio::ServiceList{});
    ASSERT_TRUE(rig.adapter.play(kPlay).has_value());
    ASSERT_EQ(rig.queue.commands.size(), 2);
    EXPECT_TRUE(std::holds_alternative<command::LoadServices>(
        rig.queue.commands[0]));
    EXPECT_TRUE(std::holds_alternative<command::StartService>(
        rig.queue.commands[1]));
    expectDeadlines(rig, 2, radio_api::kPlayReplyBudget);
}

// uses-cert: stamp GOLD 9AF5-45A9-7B4F-B9C5
TEST(TunerControlAdapter, answersAServiceThatIsNotListed)
{
    Rig rig;
    rig.lists.publish(radio_api_test::sampleList());
    rig.queue.answers = {refused(radio::RadioError::UnknownService)};
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::NotFound);
}

// uses-cert: stamp GOLD 1EE0-3357-592D-AA87
TEST(TunerControlAdapter, doesNotPlayWhenTheListCannotBeLoaded)
{
    Rig rig;
    rig.queue.answers = {std::unexpected(QueueFailure::Timeout)};
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::Timeout);
    EXPECT_EQ(rig.queue.commands.size(), 1);
}

// uses-cert: stamp GOLD F1E7-D6C3-9E66-C151
TEST(TunerControlAdapter, listsThePublishedServicesWithoutTheQueue)
{
    Rig rig;
    rig.lists.publish(radio_api_test::sampleList());
    const api::ITunerControl& port = rig.adapter;
    const auto services = port.services();
    ASSERT_TRUE(services.has_value());
    ASSERT_EQ(services->size(), 1);
    EXPECT_EQ(services->front().label, radio_api_test::kLabel);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD 1CED-0E69-FB75-0A39
TEST(TunerControlAdapter, listsNothingAndAsksNothingWithoutAList)
{
    Rig rig;
    const auto services = rig.adapter.services();
    ASSERT_TRUE(services.has_value());
    EXPECT_TRUE(services->empty());
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD 4885-B509-F6E4-244E
TEST(TunerControlAdapter, cannotSeek)
{
    Rig rig;
    EXPECT_EQ(rig.adapter.seek(api::SeekDirection::Up, api::kSeekDeadline)
                  .error(),
              PortFailure::Unavailable);
    EXPECT_TRUE(rig.queue.commands.empty());
}

}  // namespace
