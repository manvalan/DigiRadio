// uses-cert: stamp-file GOLD 79ED-5A98-220D-7A30
/// @file
/// Host tests of the radio behind the tuner port.

#include <utility>
#include <variant>

#include <gtest/gtest.h>

#include "api/long_constants.hpp"
#include "radio_api/reply_budget_constants.hpp"
#include "radio_api_samples.hpp"
#include "tuner_adapter_rig.hpp"

namespace {

using api::PortFailure;
using radio_api::QueueFailure;
using radio_api_test::Rig;
using radio_api_test::Submitted;
namespace command = radio::command;

/// The deadline of a seek.
constexpr core::Delay<core::ms> kDeadline = api::kSeekDeadline;

/// A command the radio refused.
// uses-cert: stamp GOLD 8BB5-7A72-8052-11FB
Submitted refused(radio::RadioError error)
{
    return radio::CommandStatus{std::unexpected(error), {}};
}

/// A tune request of the FM channel.
// uses-cert: stamp GOLD 142F-DD3F-F1A7-1212
api::TuneRequest fmRequest(std::uint32_t khz = radio_api_test::kFmKhz)
{
    return {.band = api::TunerBand::Fm, .frequencyKhz = khz};
}

/// A tune request of a DAB index.
// uses-cert: stamp GOLD 9660-ADD3-2EF2-266D
api::TuneRequest dabRequest(std::uint8_t index = radio_api_test::kDabIndex)
{
    return {.band = api::TunerBand::Dab, .freqIndex = index};
}

/// The sample service.
constexpr api::PlayRequest kPlay{radio_api_test::kServiceId,
                                 radio_api_test::kComponentId};

/// Every request had the deadline of this budget, from time zero.
// uses-cert: stamp GOLD 3871-7F73-3812-5212
void expectDeadlines(const Rig& rig, std::size_t requests,
                     core::Delay<core::ms> budget)
{
    EXPECT_EQ(rig.queue.deadlines,
              std::vector<std::uint64_t>(requests, static_cast<std::uint64_t>(
                  budget.value())));
}

// uses-cert: stamp GOLD CDF8-251E-4CA2-8848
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

/// The status says whether a scan holds the radio, and only while it runs.
// uses-cert: stamp GOLD FAD5-BFDE-73D1-C98B
TEST(TunerControlAdapter, saysWhileAScanHoldsTheRadio)
{
    Rig rig;
    EXPECT_FALSE(rig.adapter.status()->scanning);
    rig.box.begin({});
    EXPECT_TRUE(rig.adapter.status()->scanning);
    rig.box.finish({});
    EXPECT_FALSE(rig.adapter.status()->scanning);
}

// uses-cert: stamp GOLD 776A-470B-A82B-45FC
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

// uses-cert: stamp GOLD 641C-AC17-DF4F-221E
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
// uses-cert: stamp GOLD F459-BF71-9E8B-6589
TEST(TunerControlAdapter, carriesTheAntennaCapacitor)
{
    Rig rig;
    api::TuneRequest fm = fmRequest();
    api::TuneRequest dab = dabRequest();
    fm.antenna = dab.antenna =
        api::AntennaChoice::fixed(radio_api_test::kAntCap);
    ASSERT_TRUE(rig.adapter.tune(fm) && rig.adapter.tune(dab));
    const auto& first = std::get<command::TuneFm>(rig.queue.commands.at(0));
    const auto& second = std::get<command::TuneDab>(rig.queue.commands.at(1));
    EXPECT_EQ(first.capacitor.chipValue(), radio_api_test::kAntCap);
    EXPECT_EQ(second.capacitor.chipValue(), radio_api_test::kAntCap);
}

/// Keeps kAntCap for both bands, as calibrate-antenna would.
// uses-cert: stamp GOLD B58A-918A-A83E-CDF0
void keepTheCapacitor(Rig& rig)
{
    const auto kept =
        radio::AntennaCapacitor::make(radio_api_test::kAntCap).value();
    ASSERT_TRUE(rig.published.antennas.save(radio::Band::Fm, kept));
    ASSERT_TRUE(rig.published.antennas.save(radio::Band::Dab, kept));
}

/// The capacitors of the first FM tune and of the DAB tune after it.
// uses-cert: stamp GOLD 8F83-8E38-672C-AB11
std::pair<std::uint16_t, std::uint16_t> capacitorsSent(const Rig& rig)
{
    const auto& first = std::get<command::TuneFm>(rig.queue.commands.at(0));
    const auto& second = std::get<command::TuneDab>(rig.queue.commands.at(1));
    return {first.capacitor.chipValue(), second.capacitor.chipValue()};
}

/// R1: without one in the request the chip chooses, as in seek and scan,
/// even when a capacitor is kept for the band.
// uses-cert: stamp GOLD 4E26-1EA7-5BBE-8B79
TEST(TunerControlAdapter, tunesAutomaticallyDespiteAKeptCapacitor)
{
    Rig rig;
    keepTheCapacitor(rig);
    ASSERT_TRUE(rig.adapter.tune(fmRequest()));
    ASSERT_TRUE(rig.adapter.tune(dabRequest()));
    const auto automatic = radio::AntennaCapacitor::automatic().chipValue();
    EXPECT_EQ(capacitorsSent(rig), std::pair(automatic, automatic));
}

/// R1: "saved" sends the capacitor kept for the band.
// uses-cert: stamp GOLD 83FE-8EC4-0052-407B
TEST(TunerControlAdapter, usesTheKeptCapacitorWhenAskedFor)
{
    Rig rig;
    keepTheCapacitor(rig);
    api::TuneRequest fm = fmRequest();
    api::TuneRequest dab = dabRequest();
    fm.antenna = dab.antenna = api::AntennaChoice::saved();
    ASSERT_TRUE(rig.adapter.tune(fm) && rig.adapter.tune(dab));
    const std::uint16_t kept = radio_api_test::kAntCap;
    EXPECT_EQ(capacitorsSent(rig), std::pair(kept, kept));
}

/// R1: "saved" with nothing kept lets the chip choose.
// uses-cert: stamp GOLD 3C07-B545-9717-1DF2
TEST(TunerControlAdapter, tunesAutomaticallyWhenNothingSavedIsKept)
{
    Rig rig;
    api::TuneRequest request = fmRequest();
    request.antenna = api::AntennaChoice::saved();
    ASSERT_TRUE(rig.adapter.tune(request));
    const auto& sent = std::get<command::TuneFm>(rig.queue.commands.at(0));
    EXPECT_EQ(sent.capacitor.chipValue(),
              radio::AntennaCapacitor::automatic().chipValue());
}

/// A capacitor in the request wins over the one kept for the band.
// uses-cert: stamp GOLD 0592-C38D-4A15-E0FE
TEST(TunerControlAdapter, prefersTheRequestedCapacitorToTheKeptOne)
{
    Rig rig;
    const auto kept =
        radio::AntennaCapacitor::make(radio_api_test::kAntCap).value();
    ASSERT_TRUE(rig.published.antennas.save(radio::Band::Fm, kept));
    api::TuneRequest request = fmRequest();
    request.antenna = api::AntennaChoice::fixed(radio_api_test::kOtherAntCap);
    ASSERT_TRUE(rig.adapter.tune(request));
    const auto& sent = std::get<command::TuneFm>(rig.queue.commands.at(0));
    EXPECT_EQ(sent.capacitor.chipValue(), radio_api_test::kOtherAntCap);
}

/// A capacitor past the chip sends nothing.
// uses-cert: stamp GOLD 5F9C-354A-AD48-6095
TEST(TunerControlAdapter, rejectsACapacitorPastTheChip)
{
    Rig rig;
    api::TuneRequest request = fmRequest();
    request.antenna = api::AntennaChoice::fixed(radio_api_test::kBadAntCap);
    EXPECT_EQ(rig.adapter.tune(request).error(), PortFailure::Rejected);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD 1452-D9B9-5680-96D2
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

// uses-cert: stamp GOLD 60BC-5A7E-65AA-3426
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

// uses-cert: stamp GOLD 3ED0-26B3-8730-8A08
TEST(TunerControlAdapter, playsFromThePublishedList)
{
    Rig rig;
    rig.published.lists.publish(radio_api_test::sampleList());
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

// uses-cert: stamp GOLD F3C5-BDD4-27DF-FED4
TEST(TunerControlAdapter, loadsTheListBeforePlayingWithinOneDeadline)
{
    Rig rig;
    rig.published.lists.publish(radio::ServiceList{});
    ASSERT_TRUE(rig.adapter.play(kPlay).has_value());
    ASSERT_EQ(rig.queue.commands.size(), 2);
    EXPECT_TRUE(std::holds_alternative<command::LoadServices>(
        rig.queue.commands[0]));
    EXPECT_TRUE(std::holds_alternative<command::StartService>(
        rig.queue.commands[1]));
    expectDeadlines(rig, 2, radio_api::kPlayReplyBudget);
}

/// Nothing published at all: the list is loaded first, as for an empty one.
// uses-cert: stamp GOLD 6D47-C616-0B50-C6B3
TEST(TunerControlAdapter, loadsTheListWhenNoneIsPublished)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.play(kPlay).has_value());
    ASSERT_EQ(rig.queue.commands.size(), 2);
    EXPECT_TRUE(std::holds_alternative<command::LoadServices>(
        rig.queue.commands.front()));
}

// uses-cert: stamp GOLD 3585-7F07-0F5E-3C94
TEST(TunerControlAdapter, answersAServiceThatIsNotListed)
{
    Rig rig;
    rig.published.lists.publish(radio_api_test::sampleList());
    rig.queue.answers = {refused(radio::RadioError::UnknownService)};
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::NotFound);
}

/// A caller that must not be held asks for short budgets.
// uses-cert: stamp GOLD 3F09-9B0A-A671-3782
TEST(TunerControlAdapter, waitsNoLongerThanTheBudgetsItIsGiven)
{
    Rig rig;
    radio_api::TunerControlAdapter background{
        {rig.queue, rig.health, rig.published.lists, rig.time,
         rig.published.programme, rig.published.rds, rig.scans},
        rig.published.antennas, radio_api::kBackgroundReplyBudgets,
        radio::TuneOrigin::Resume};
    ASSERT_TRUE(background.tune(dabRequest()).has_value());
    rig.published.lists.publish(radio_api_test::sampleList());
    ASSERT_TRUE(background.play(kPlay).has_value());
    expectDeadlines(rig, 2, radio_api::kBackgroundReplyBudget);
}

/// The tunes of the routes say they come from a person.
// uses-cert: stamp GOLD 7D78-7D74-7AAA-4B7A
TEST(TunerControlAdapter, tunesForAPersonWhenBuiltForTheRoutes)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.tune(fmRequest()));
    ASSERT_TRUE(rig.adapter.tune(dabRequest()));
    const auto& first = std::get<command::TuneFm>(rig.queue.commands.at(0));
    const auto& second = std::get<command::TuneDab>(rig.queue.commands.at(1));
    EXPECT_EQ(first.origin, radio::TuneOrigin::Person);
    EXPECT_EQ(second.origin, radio::TuneOrigin::Person);
}

/// The tunes of the adapter of the resume say so.
// uses-cert: stamp GOLD 8FB8-06CC-2725-5CDE
TEST(TunerControlAdapter, tunesForTheResumeWhenBuiltForIt)
{
    Rig rig;
    radio_api::TunerControlAdapter resume{
        {rig.queue, rig.health, rig.published.lists, rig.time,
         rig.published.programme, rig.published.rds, rig.scans},
        rig.published.antennas, radio_api::kBackgroundReplyBudgets,
        radio::TuneOrigin::Resume};
    ASSERT_TRUE(resume.tune(fmRequest()) && resume.tune(dabRequest()));
    const auto& first = std::get<command::TuneFm>(rig.queue.commands.at(0));
    const auto& second = std::get<command::TuneDab>(rig.queue.commands.at(1));
    EXPECT_EQ(first.origin, radio::TuneOrigin::Resume);
    EXPECT_EQ(second.origin, radio::TuneOrigin::Resume);
}

// uses-cert: stamp GOLD 41DD-18CA-A9D4-E758
TEST(TunerControlAdapter, doesNotPlayWhenTheListCannotBeLoaded)
{
    Rig rig;
    rig.queue.answers = {std::unexpected(QueueFailure::Timeout)};
    EXPECT_EQ(rig.adapter.play(kPlay).error(), PortFailure::Timeout);
    EXPECT_EQ(rig.queue.commands.size(), 1);
}

// uses-cert: stamp GOLD 8FEC-84FD-A3C4-8D95
TEST(TunerControlAdapter, listsThePublishedServicesWithoutTheQueue)
{
    Rig rig;
    rig.published.lists.publish(radio_api_test::sampleList());
    const api::ITunerControl& port = rig.adapter;
    const auto services = port.services();
    ASSERT_TRUE(services.has_value());
    ASSERT_EQ(services->size(), 1);
    EXPECT_EQ(services->front().label, radio_api_test::kLabel);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD 6E74-3C29-C644-C4E9
TEST(TunerControlAdapter, listsNothingAndAsksNothingWithoutAList)
{
    Rig rig;
    const auto services = rig.adapter.services();
    ASSERT_TRUE(services.has_value());
    EXPECT_TRUE(services->empty());
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD F264-9BBE-11FC-6237
TEST(TunerControlAdapter, seekWaitsNoLongerThanItsDeadline)
{
    Rig rig;
    rig.box.begin({});

    EXPECT_EQ(rig.adapter.seek(api::SeekDirection::Up, kDeadline).error(),
              api::PortFailure::Timeout);
    ASSERT_EQ(rig.queue.commands.size(), 2U);
    EXPECT_TRUE(std::holds_alternative<radio::command::CancelScan>(
        rig.queue.commands.back()));
}

/// The published label and tags reach the DAB part of the status.
// uses-cert: stamp GOLD D2CE-7381-2FAB-F7D2
TEST(TunerControlAdapter, showsTheProgrammeOnAir)
{
    Rig rig;
    rig.health.value.chip = {radio::Band::Dab, radio::ChipRun::Booted};
    rig.health.value.dab = radio::DabSignal{};
    radio::ProgrammeMetadata metadata;
    metadata.label.text.push(U'a');
    metadata.label.item.title.push(U't');
    metadata.label.item.artist.push(U'n');
    rig.published.programme.publish(metadata);
    const auto view = rig.adapter.status();
    ASSERT_TRUE(view.has_value() && view->dab.has_value());
    EXPECT_EQ(view->dab->programme.dynamicLabel, api::UiText{"a"});
    EXPECT_EQ(view->dab->programme.dlPlus.title, api::UiText{"t"});
    EXPECT_EQ(view->dab->programme.dlPlus.artist, api::UiText{"n"});
}

/// A snapshot whose station has a PI, a PTY and a clock time.
// uses-cert: stamp GOLD A0B8-19CC-3EB2-9964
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
// uses-cert: stamp GOLD 66C4-93FA-6DA5-9D7E
TEST(TunerControlAdapter, addsThePublishedRdsOnFm)
{
    Rig rig;
    rig.health.value.fm = radio::FmSignal{};
    rig.published.rds.publish(heard());
    const auto status = rig.adapter.status();
    ASSERT_TRUE(status.has_value() && status->fm.has_value());
    ASSERT_TRUE(status->fm->rds.programId.has_value());
    EXPECT_EQ(status->fm->rds.programId->value(), 1);
    EXPECT_EQ(status->fm->rds.programmeType->value(), 2);
    EXPECT_EQ(status->fm->rds.clockUtc->fromOrigin().value(), 1);
    EXPECT_TRUE(status->fm->rds.stationName.empty());
    EXPECT_TRUE(rig.queue.commands.empty());
}

/// The seek budget leaves the margin to answer.
// uses-cert: stamp GOLD E1B6-135F-45A5-49C3
TEST(TunerControlAdapter, asksASeekWithAShorterBudget)
{
    Rig rig;
    rig.box.begin({});
    rig.box.finish({.state = radio::ScanState::Failed});

    EXPECT_EQ(rig.adapter.seek(api::SeekDirection::Down, kDeadline).error(),
              api::PortFailure::TuneFailed);
    const auto& sent = std::get<radio::command::StartScan>(
        rig.queue.commands.front());
    EXPECT_EQ(sent.request.way, radio::SeekWay::Down);
    EXPECT_EQ(sent.request.budget,
              kDeadline - radio_api::kScanReplyMargin);
}

/// A seek that ended on a station answers its frequency.
// uses-cert: stamp GOLD 99F4-2329-546E-840E
TEST(TunerControlAdapter, answersTheStationOfTheSeek)
{
    Rig rig;
    rig.box.begin({});
    const core::Frequency<core::kHz> khz{radio_api_test::kFmKhz};
    rig.box.add(radio::FoundFm{.frequency = *radio::FmFrequency::make(khz)});
    rig.box.finish({});

    EXPECT_EQ(rig.adapter.seek(api::SeekDirection::Up, kDeadline), khz);
}


}  // namespace
