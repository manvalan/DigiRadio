// uses-cert: stamp-file GOLD 595C-C21B-3D05-B7EE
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
// uses-cert: stamp GOLD 565A-3189-D2E2-3D25
void prepare(ServiceRig& rig)
{
    const radio::RadioCommand tune = radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex),
        radio::TuneOrigin::Person};
    ASSERT_TRUE(rig.service.handle(tune).outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::LoadServices{})
                    .outcome.has_value());
    rig.bench.journal.clear();
}

/// The command failed for this reason.
// uses-cert: stamp GOLD 6965-99F0-7A63-BEBF
void expectError(const radio::CommandStatus& status, radio::RadioError error)
{
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), error);
}

}  // namespace

/// The list read is what services() hands out.
// uses-cert: stamp GOLD C513-9230-FD22-AE00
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
// uses-cert: stamp GOLD 985F-188F-BE15-AC98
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
// uses-cert: stamp GOLD 8B80-D6EC-A723-DC0F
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
// uses-cert: stamp GOLD 7CCF-1C35-631F-1A8E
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
// uses-cert: stamp GOLD 2E34-9D22-57B1-EB82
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
// uses-cert: stamp GOLD 199C-AC49-D9AC-B629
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
// uses-cert: stamp GOLD 83FA-0029-F31B-361C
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
// uses-cert: stamp GOLD 05EF-8896-CDFC-EE6E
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
// uses-cert: stamp GOLD 82EB-1B97-0469-A560
TEST(RadioServiceRefresh, ReadsTheListOnceTheChipHasIt)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service
                    .handle(radio::command::TuneDab{*radio::DabChannel::
                        fromIndex(radio_test::kLastIndex),
                        radio::TuneOrigin::Person})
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
// uses-cert: stamp GOLD D516-EF34-763A-939F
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

/// The same on FM, RSQ then ACF; the RDS has its own job.
// uses-cert: stamp GOLD C4B8-6E10-E59C-B18C
TEST(RadioServiceRefresh, ReadsTheFmSignal)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(radio::command::Boot{radio::Band::Fm})
                    .outcome.has_value());
    rig.bench.journal.clear();
    const auto status = rig.service.handle(radio::command::Refresh{});
    const std::vector<std::uint32_t> expected = {radio_test::kSeenFmRsq,
                                                 radio_test::kSeenFmAcf};
    EXPECT_EQ(rig.opcodes(), expected);
    EXPECT_TRUE(status.health.fm.has_value());
}

/// With nothing booted there is nothing to read, and the last failure
/// stays visible.
// uses-cert: stamp GOLD 1EB3-B4B7-FC2D-2F38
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
// uses-cert: stamp GOLD ADB5-6D9A-2045-B437
TEST(RadioServiceRefresh, AnalogOffUsesNoBus)
{
    ServiceRig rig;
    rig.seams.analog.on = false;
    const auto status = rig.service.handle(radio::command::Refresh{});
    expectError(status, radio::RadioError::AnalogOff);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// health() is read by other tasks while the radio task works.
// uses-cert: stamp GOLD 9088-4D2F-BCD4-D8CD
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
// uses-cert: stamp GOLD 8399-37C1-8287-5F12
TEST(RadioServiceDab, ATuneCommandCarriesTheAntennaCapacitor)
{
    ServiceRig rig;
    const auto dab =
        radio::AntennaCapacitor::make(radio_test::kDabForcedAntCap);
    const auto fm =
        radio::AntennaCapacitor::make(radio_test::kForcedAntCap);
    const radio::RadioCommand tuneDab = radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex),
        radio::TuneOrigin::Person, *dab};
    ASSERT_TRUE(rig.service.handle(tuneDab).outcome.has_value());
    EXPECT_TRUE(std::ranges::equal(rig.chip.tune(),
                                   radio_test::kTuneLastForcedBytes));
    const radio::RadioCommand tuneFm = radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz), radio::TuneOrigin::Person, *fm};
    ASSERT_TRUE(rig.service.handle(tuneFm).outcome.has_value());
    EXPECT_TRUE(std::ranges::equal(rig.chip.tune(),
                                   radio_test::kTuneMidForcedBytes));
}

/// Booted on DAB and never asked for the services, a tune still gives the
/// chip the frequency list before DAB_TUNE_FREQ.
// uses-cert: stamp GOLD 6E1C-B1D5-FF5A-00F6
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
                        *radio::DabChannel::fromIndex(radio_test::kLastIndex),
                        radio::TuneOrigin::Person})
                    .outcome.has_value());
    const auto sent = rig.opcodes();
    const auto plan = std::ranges::find(sent, radio_test::kSeenFreqList);
    const auto tune = std::ranges::find(sent, radio_test::kSeenDabTune);
    ASSERT_NE(tune, sent.end());
    EXPECT_LT(plan, tune);
}
