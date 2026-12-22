// uses-cert: stamp-file GOLD 6CDD-0BF5-9B7D-832B
/// @file
/// Host tests of the radio behind the tuner port.

#include <variant>

#include <gtest/gtest.h>

#include "radio/metadata_box.hpp"

#include "fake_radio_command_queue.hpp"
#include "fake_radio_health_source.hpp"
#include "fake_radio_time.hpp"
#include "radio/rds_box.hpp"
#include "radio/rds_decoder.hpp"
#include "radio_api/reply_budget_constants.hpp"
#include "radio_api/tuner_control_adapter.hpp"
#include "radio_api_samples.hpp"

namespace {

using api::PortFailure;
using radio_api::QueueFailure;
using radio_api_test::Submitted;
namespace command = radio::command;

/// The adapter over the fakes.
// uses-cert: stamp GOLD 8B50-EE3C-F585-BB81
struct Rig {
    radio_api_test::FakeRadioCommandQueue queue;
    radio_test::FakeRadioHealthSource health;
    radio::ServiceListBox lists;
    radio::MetadataBox programme;
    radio_test::FakeRadioTime time;
    radio::RdsBox rds;
    radio_api::TunerControlAdapter adapter{
        {queue, health, lists, time, programme, rds}};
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
// uses-cert: stamp GOLD C8FA-CAFC-A3F3-6D03
void expectDeadlines(const Rig& rig, std::size_t requests,
                     core::Delay<core::ms> budget)
{
    EXPECT_EQ(rig.queue.deadlines,
              std::vector<std::uint64_t>(requests, static_cast<std::uint64_t>(
                  budget.value())));
}

// uses-cert: stamp GOLD 8C74-BAB8-246C-A60D
TEST(TunerControlAdapter, readsTheStatusWithoutTheQueue)
{
    Rig rig;
    rig.health.value.analog = radio::AnalogSupply::On;
    rig.health.value.chip = {radio::Band::Dab, radio::ChipRun::Booted};
    const api::ITunerControl& port = rig.adapter;
    const auto status = port.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_TRUE(status->booted);
    EXPECT_EQ(status->band, api::TunerBand::Dab);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD DC72-307A-9C2C-B3F9
TEST(TunerControlAdapter, tunesFmAndAnswersTheStateAfterIt)
{
    Rig rig;
    radio::RadioHealth after{};
    after.analog = radio::AnalogSupply::On;
    after.chip = {radio::Band::Fm, radio::ChipRun::Booted};
    rig.queue.answers = {radio::CommandStatus{{}, after}};
    const auto status = rig.adapter.tune(fmRequest());
    ASSERT_TRUE(status.has_value());
    EXPECT_TRUE(status->booted);
    const auto& sent = std::get<command::TuneFm>(rig.queue.commands.at(0));
    EXPECT_EQ(sent.frequency.frequency().value(), radio_api_test::kFmKhz);
    EXPECT_EQ(sent.capacitor.chipValue(), 0);
    expectDeadlines(rig, 1, radio_api::kTuneReplyBudget);
}

// uses-cert: stamp GOLD 4432-A6E0-5F00-DBFE
TEST(TunerControlAdapter, tunesDab)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.tune(dabRequest()).has_value());
    const auto& sent = std::get<command::TuneDab>(rig.queue.commands.at(0));
    EXPECT_EQ(sent.channel.index(),
              radio::DabChannelIndex{radio_api_test::kDabIndex});
    expectDeadlines(rig, 1, radio_api::kTuneReplyBudget);
}

/// The capacitor of the request reaches the command of both bands.
// uses-cert: stamp GOLD 1A2C-9322-4D76-B779
TEST(TunerControlAdapter, carriesTheAntennaCapacitor)
{
    Rig rig;
    api::TuneRequest fm = fmRequest();
    api::TuneRequest dab = dabRequest();
    fm.antCap = dab.antCap = radio_api_test::kAntCap;
    ASSERT_TRUE(rig.adapter.tune(fm) && rig.adapter.tune(dab));
    const auto& first = std::get<command::TuneFm>(rig.queue.commands.at(0));
    const auto& second = std::get<command::TuneDab>(rig.queue.commands.at(1));
    EXPECT_EQ(first.capacitor.chipValue(), radio_api_test::kAntCap);
    EXPECT_EQ(second.capacitor.chipValue(), radio_api_test::kAntCap);
}

/// A capacitor past the chip sends nothing.
// uses-cert: stamp GOLD B231-D97A-DB25-260F
TEST(TunerControlAdapter, rejectsACapacitorPastTheChip)
{
    Rig rig;
    api::TuneRequest request = fmRequest();
    request.antCap = radio_api_test::kBadAntCap;
    EXPECT_EQ(rig.adapter.tune(request).error(), PortFailure::Rejected);
    EXPECT_TRUE(rig.queue.commands.empty());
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

// uses-cert: stamp GOLD 94F2-EEFF-0C6E-C9D0
TEST(TunerControlAdapter, playsFromThePublishedList)
{
    Rig rig;
    rig.lists.publish(radio_api_test::sampleList());
    ASSERT_TRUE(rig.adapter.play(kPlay).has_value());
    ASSERT_EQ(rig.queue.commands.size(), 1);
    const auto& sent =
        std::get<command::StartService>(rig.queue.commands[0]);
    EXPECT_EQ(sent.service.serviceId,
              radio::DabServiceId{radio_api_test::kServiceId});
    EXPECT_EQ(sent.service.componentId,
              radio::DabComponentId{radio_api_test::kComponentId});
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

// uses-cert: stamp GOLD EE40-0B72-D573-0BD2
TEST(TunerControlAdapter, cannotSeek)
{
    Rig rig;
    EXPECT_EQ(rig.adapter.seek(api::SeekDirection::Up).error(),
              PortFailure::Unavailable);
    EXPECT_TRUE(rig.queue.commands.empty());
}

/// The published label and tags reach the DAB part of the status.
// uses-cert: stamp GOLD E79B-19C5-250D-DAEF
TEST(TunerControlAdapter, showsTheProgrammeOnAir)
{
    Rig rig;
    rig.health.value.chip = {radio::Band::Dab, radio::ChipRun::Booted};
    rig.health.value.dab = radio::DabSignal{};
    radio::ProgrammeMetadata metadata;
    metadata.label.text.push(U'a');
    metadata.label.item.title.push(U't');
    metadata.label.item.artist.push(U'n');
    rig.programme.publish(metadata);
    const auto view = rig.adapter.status();
    ASSERT_TRUE(view.has_value() && view->dab.has_value());
    EXPECT_EQ(view->dab->programme.dynamicLabel, api::UiText{"a"});
    EXPECT_EQ(view->dab->programme.dlPlus.title, api::UiText{"t"});
    EXPECT_EQ(view->dab->programme.dlPlus.artist, api::UiText{"n"});
}

/// A snapshot whose station has a PI, a PTY and a clock time.
// uses-cert: stamp GOLD 0A27-6DC6-0FDF-9938
radio::RdsSnapshot heard()
{
    radio::RdsSnapshot snapshot{};
    snapshot.station = {*radio::RdsProgramId::make(1),
                        *radio::ProgrammeType::make(2)};
    snapshot.clock.latest = radio::FmTimeReading{
        radio::UtcTime{core::Delay<core::s>{1}},
        core::Instant<core::ms>{core::Delay<core::ms>{0}}};
    return snapshot;
}

/// The status of FM carries the published RDS and asks nothing.
// uses-cert: stamp GOLD 42B7-3AAE-30E6-9710
TEST(TunerControlAdapter, addsThePublishedRdsOnFm)
{
    Rig rig;
    rig.health.value.fm = radio::FmSignal{};
    rig.rds.publish(heard());
    const auto status = rig.adapter.status();
    ASSERT_TRUE(status.has_value() && status->fm.has_value());
    ASSERT_TRUE(status->fm->rds.programId.has_value());
    EXPECT_EQ(status->fm->rds.programId->value(), 1);
    EXPECT_EQ(status->fm->rds.programmeType->value(), 2);
    EXPECT_EQ(status->fm->rds.clockUtc->fromOrigin().value(), 1);
    EXPECT_TRUE(status->fm->rds.stationName.empty());
    EXPECT_TRUE(rig.queue.commands.empty());
}

}  // namespace
