// uses-cert: stamp-file GOLD CC4F-B339-E469-7563
/// @file
/// Host tests of the DAB services and of the refresh of the radio service.

#include <algorithm>
#include <thread>

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "dab_test_constants.hpp"
#include "fm_test_constants.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::ServiceRig;

/// A service of the canned ensemble, and another of its components.
constexpr radio::DabServiceRef kService{radio_test::kFirstServiceId,
                                        radio_test::kFirstComponents[0]};
constexpr radio::DabServiceRef kOtherComponent{
    radio_test::kFirstServiceId, radio_test::kFirstComponents[1]};

/// A service and a component that the ensemble does not have.
constexpr radio::DabServiceRef kNoSuchService{
    radio_test::kServiceId, radio_test::kFirstComponents[0]};
constexpr radio::DabServiceRef kNoSuchComponent{
    radio_test::kFirstServiceId, radio_test::kComponentId};

/// Tunes DAB and loads the list: the start of every service test.
// uses-cert: stamp GOLD 18CC-8BEF-79B5-5704
void prepare(ServiceRig& rig)
{
    const radio::RadioCommand tune = radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)};
    ASSERT_TRUE(rig.service.handle(tune).outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::LoadServices{})
                    .outcome.has_value());
    rig.bench.journal.clear();
}

/// The command failed for this reason.
// uses-cert: stamp GOLD 856A-84D1-7305-6EBD
void expectError(const radio::CommandStatus& status, radio::RadioError error)
{
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), error);
}

}  // namespace

/// The list read is what services() hands out.
// uses-cert: stamp GOLD 0FB9-070C-60B6-25E5
TEST(RadioServiceDab, LoadServicesKeepsTheList)
{
    ServiceRig rig;
    prepare(rig);
    const auto list = rig.service.publications().services;
    ASSERT_TRUE(list.has_value());
    ASSERT_EQ(list->services().size(), 2);
    EXPECT_EQ(list->services()[0].name(), radio_test::kFirstLabel);
}

/// An ensemble whose list does not fit one read shows as a failure in the
/// health, not as an empty list.
// uses-cert: stamp GOLD 074F-1E94-997E-AB2D
TEST(RadioServiceDab, AListBeyondTheReadLimitIsAnError)
{
    ServiceRig rig;
    prepare(rig);
    rig.chip.replies().announceHugeList();
    const auto status = rig.service.handle(radio::command::LoadServices{});
    expectError(status, radio::RadioError::BadReply);
    EXPECT_EQ(rig.service.health().lastError, radio::RadioError::BadReply);
    EXPECT_FALSE(rig.service.publications().services.has_value());
}

/// Without a loaded list no service starts and no byte goes out.
// uses-cert: stamp GOLD 9BBB-D012-8913-B2C7
TEST(RadioServiceDab, StartWithoutAListIsRefused)
{
    ServiceRig rig;
    const auto status =
        rig.service.handle(radio::command::StartService{kService});
    expectError(status, radio::RadioError::NotReady);
    EXPECT_EQ(status.health.lastError, radio::RadioError::NotReady);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// Start, then stop what was started; a second stop has nothing to do.
// uses-cert: stamp GOLD AD0C-D37C-0443-AFA9
TEST(RadioServiceDab, StartThenStop)
{
    ServiceRig rig;
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StartService{kService})
                    .outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::StopService{})
                    .outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::StopService{})
                    .outcome.has_value());
    const std::vector<std::uint32_t> expected = {radio_test::kSeenStart,
                                                 radio_test::kSeenStop};
    EXPECT_EQ(rig.opcodes(), expected);
}

/// A service or component outside the list is refused: no byte goes out
/// and what plays goes on.
// uses-cert: stamp GOLD AF56-F625-9756-062A
TEST(RadioServiceDab, StartingWhatIsNotListedIsRefused)
{
    ServiceRig rig;
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StartService{kService})
                    .outcome.has_value());
    rig.bench.journal.clear();
    for (const auto& wanted : {kNoSuchService, kNoSuchComponent}) {
        const auto status =
            rig.service.handle(radio::command::StartService{wanted});
        expectError(status, radio::RadioError::UnknownService);
    }
    EXPECT_TRUE(rig.opcodes().empty());
}

/// Starting a second service stops the one that plays first.
// uses-cert: stamp GOLD 9C8E-911E-DAD3-122A
TEST(RadioServiceDab, StartStopsThePreviousService)
{
    ServiceRig rig;
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StartService{kService})
                    .outcome.has_value());
    rig.bench.journal.clear();
    ASSERT_TRUE(
        rig.service.handle(radio::command::StartService{kOtherComponent})
            .outcome.has_value());
    const std::vector<std::uint32_t> expected = {radio_test::kSeenStop,
                                                 radio_test::kSeenStart};
    EXPECT_EQ(rig.opcodes(), expected);
}

/// A new tune forgets the list and what was playing.
// uses-cert: stamp GOLD EAED-5251-93C7-180A
TEST(RadioServiceDab, RetuningForgetsTheService)
{
    ServiceRig rig;
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StartService{kService})
                    .outcome.has_value());
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StopService{})
                    .outcome.has_value());
    EXPECT_TRUE(rig.opcodes().empty());
}

/// Losing the analog side drops the list.
// uses-cert: stamp GOLD DFA2-151E-B08D-5F8E
TEST(RadioServiceDab, AnalogDroppingDropsTheList)
{
    ServiceRig rig;
    prepare(rig);
    rig.seams.analog.on = false;
    const auto status =
        rig.service.handle(radio::command::StartService{kService});
    expectError(status, radio::RadioError::AnalogOff);
    EXPECT_FALSE(rig.service.publications().services.has_value());
    EXPECT_FALSE(status.health.dab.has_value());
}

/// The list is read by the refresh that finds it ready, not before.
// uses-cert: stamp GOLD 1877-A113-4A3D-0FA1
TEST(RadioServiceRefresh, ReadsTheListOnceTheChipHasIt)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service
                    .handle(radio::command::TuneDab{*radio::DabChannel::
                        fromIndex(radio_test::kLastIndex)})
                    .outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::Refresh{})
                    .outcome.has_value());
    EXPECT_FALSE(rig.service.publications().services.has_value());
    rig.chip.replies().announceList();
    ASSERT_TRUE(rig.service.handle(radio::command::Refresh{})
                    .outcome.has_value());
    ASSERT_TRUE(rig.service.publications().services.has_value());
    EXPECT_EQ(rig.service.publications().services->services().size(), 2);
}

/// Refresh reads the signal of the running band again, and nothing else.
// uses-cert: stamp GOLD 45CF-784B-12BE-7105
TEST(RadioServiceRefresh, ReadsTheSignalOfTheBand)
{
    ServiceRig rig;
    prepare(rig);
    const auto status = rig.service.handle(radio::command::Refresh{});
    ASSERT_TRUE(status.outcome.has_value());
    const std::vector<std::uint32_t> expected = {radio_test::kSeenDigrad,
                                                 radio_test::kSeenEvents};
    EXPECT_EQ(rig.opcodes(), expected);
    EXPECT_TRUE(status.health.dab.has_value());
    EXPECT_TRUE(rig.service.publications().services.has_value());
}

/// The same on FM.
// uses-cert: stamp GOLD 7878-13A2-1282-742A
TEST(RadioServiceRefresh, ReadsTheFmSignal)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(radio::command::Boot{radio::Band::Fm})
                    .outcome.has_value());
    rig.bench.journal.clear();
    const auto status = rig.service.handle(radio::command::Refresh{});
    const std::vector<std::uint32_t> expected = {radio_test::kSeenFmRsq,
                                                 radio_test::kSeenFmRds};
    EXPECT_EQ(rig.opcodes(), expected);
    EXPECT_TRUE(status.health.fm.has_value());
}

/// With nothing booted there is nothing to read, and the last failure
/// stays visible.
// uses-cert: stamp GOLD E52B-0342-38F1-0FDC
TEST(RadioServiceRefresh, KeepsTheLastFailure)
{
    ServiceRig rig;
    static_cast<void>(
        rig.service.handle(radio::command::StartService{kService}));
    const auto status = rig.service.handle(radio::command::Refresh{});
    EXPECT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.health.lastError, radio::RadioError::NotReady);
    EXPECT_EQ(rig.chip.transfers(), 0);
    EXPECT_EQ(rig.seams.alive.beats, 2);
}

/// Refresh is a chip command too.
// uses-cert: stamp GOLD 4F9A-FE85-6085-BA13
TEST(RadioServiceRefresh, AnalogOffUsesNoBus)
{
    ServiceRig rig;
    rig.seams.analog.on = false;
    const auto status = rig.service.handle(radio::command::Refresh{});
    expectError(status, radio::RadioError::AnalogOff);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// health() is read by other tasks while the radio task works.
// uses-cert: stamp GOLD 2A64-09D9-2CD0-2A87
TEST(RadioServiceThreads, HealthIsReadWhileCommandsRun)
{
    ServiceRig rig;
    std::size_t seen = 0;
    std::thread reader([&] {
        for (std::size_t i = 0; i < radio_test::kConcurrentReads; ++i) {
            const auto supply = rig.service.health().analog;
            seen += supply == radio::AnalogSupply::On ? 1 : 0;
        }
    });
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::Refresh{})
                    .outcome.has_value());
    reader.join();
    EXPECT_EQ(seen, radio_test::kConcurrentReads);
}

/// The capacitor of a command reaches the tune bytes of the chip.
// uses-cert: stamp GOLD 74F3-D56E-A1DC-FF11
TEST(RadioServiceDab, ATuneCommandCarriesTheAntennaCapacitor)
{
    ServiceRig rig;
    const auto dab =
        radio::AntennaCapacitor::make(radio_test::kDabForcedAntCap);
    const auto fm =
        radio::AntennaCapacitor::make(radio_test::kForcedAntCap);
    const radio::RadioCommand tuneDab = radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex), *dab};
    ASSERT_TRUE(rig.service.handle(tuneDab).outcome.has_value());
    EXPECT_TRUE(std::ranges::equal(rig.chip.tune(),
                                   radio_test::kTuneLastForcedBytes));
    const radio::RadioCommand tuneFm = radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz), *fm};
    ASSERT_TRUE(rig.service.handle(tuneFm).outcome.has_value());
    EXPECT_TRUE(std::ranges::equal(rig.chip.tune(),
                                   radio_test::kTuneMidForcedBytes));
}

/// Booted on DAB and never asked for the services, a tune still gives the
/// chip the frequency list before DAB_TUNE_FREQ.
// uses-cert: stamp GOLD F205-3065-15F1-7565
TEST(RadioServiceDab, ATuneAfterABootAloneSendsThePlanFirst)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(radio::command::Boot{radio::Band::Dab})
                    .outcome.has_value());
    const auto booted = rig.opcodes();
    EXPECT_EQ(std::ranges::count(booted, radio_test::kSeenFreqList), 0);
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.service
                    .handle(radio::command::TuneDab{
                        *radio::DabChannel::fromIndex(radio_test::kLastIndex)})
                    .outcome.has_value());
    const auto sent = rig.opcodes();
    const auto plan = std::ranges::find(sent, radio_test::kSeenFreqList);
    const auto tune = std::ranges::find(sent, radio_test::kSeenDabTune);
    ASSERT_NE(tune, sent.end());
    EXPECT_LT(plan, tune);
}
