// uses-cert: stamp-file GOLD 7DA2-604B-42CC-7F4C
/// @file
/// Tests of the three parts of the "services" health section.
#include <gtest/gtest.h>

#include <atomic>
#include <string>
#include <thread>

#include "compose/playback_health.hpp"
#include "compose/resume_job.hpp"
#include "compose/source_health.hpp"
#include "compose/stations_health.hpp"
#include "instant_at.hpp"
#include "services_compose/compose_rig.hpp"
#include "services_compose/compose_test_constants.hpp"
#include "services_compose/listening_rig.hpp"
#include "svc/playback_constants.hpp"
#include "svc/station_constants.hpp"
#include "../section_text.hpp"

namespace {

using compose_test::kMemberMarkBytes;
using svc::AudioSource;
using test_time::at;

/// Bytes of the part as a member of its section.
// uses-cert: stamp GOLD CA73-D61B-2377-8A97
std::size_t memberBytes(const boot::IHealthSection& part)
{
    return part.name().text().size() + kMemberMarkBytes +
           boot_test::textOf(part.renderValue()).value_or("").size();
}

/// A station on that frequency.
// uses-cert: stamp GOLD 2231-AEEA-8236-C1DA
svc::Station fmStation(std::uint32_t khz)
{
    return *svc::Station::fm(core::Frequency<core::kHz>{khz},
                             *svc::StationName::make("radio"));
}

/// The stations part over the watched store.
// uses-cert: stamp GOLD 3F7A-088A-5AE7-34C4
class StationsHealthFixture : public ::testing::Test {
protected:
    compose_test::StoreRig rig_;
    compose::StationsHealth part_{rig_.stations, rig_.migration, rig_.watch};
};

/// The playback and source parts over the wired rig.
// uses-cert: stamp GOLD B654-CE88-5DBE-BF02
class ListeningHealthFixture : public ::testing::Test {
protected:
    compose_test::ListeningRig rig_;
    compose::ResumeJob resumeJob_{rig_.resume};
    compose::SourceSyncJob syncJob_{rig_.selector, resumeJob_};
    compose::StandbyLedger ledger_{rig_.selector, rig_.cycle};
    compose::PlaybackHealth playback_{rig_.memory, resumeJob_};
    compose::SourceHealth source_{rig_.selector, ledger_, syncJob_};
};

}  // namespace

/// Before any load the list is not loaded and counts nothing.
// uses-cert: stamp GOLD D6D7-161B-5CD9-1503
TEST_F(StationsHealthFixture, SaysNotLoadedBeforeTheBoot)
{
    EXPECT_EQ(part_.name().text(), "stations");
    EXPECT_EQ(boot_test::textOf(part_.renderValue()),
              R"({"list":"not_loaded","n":0,"mig":"not_run","skip":0})");
}

/// The count follows the list once it is settled.
// uses-cert: stamp GOLD 4528-BCA6-0C38-1D72
TEST_F(StationsHealthFixture, ShowsConditionCountAndMigration)
{
    ASSERT_TRUE(rig_.watch.load());
    ASSERT_TRUE(rig_.stations.add(fmStation(compose_test::kStationKhz)));
    ASSERT_TRUE(rig_.stations.add(fmStation(compose_test::kOtherStationKhz)));

    EXPECT_EQ(boot_test::textOf(part_.renderValue()),
              R"({"list":"loaded","n":2,"mig":"nothing","skip":0})");
}

/// A damaged saved list is told apart, and the part stays in its quota.
// uses-cert: stamp GOLD 1834-13CC-2B88-D098
TEST_F(StationsHealthFixture, ShowsAnUnreadableListWithinTheQuota)
{
    rig_.kv.values.state().values[svc::StoreKey::Stations] = {1};
    static_cast<void>(rig_.watch.load());

    EXPECT_EQ(boot_test::textOf(part_.renderValue()),
              R"({"list":"unreadable","n":0,"mig":"not_needed","skip":0})");
    EXPECT_LE(memberBytes(part_), compose_test::kStationsQuotaBytes);
}

/// A full list fits too.
// uses-cert: stamp GOLD 5256-32FF-3813-6E5B
TEST_F(StationsHealthFixture, FullListFitsTheQuota)
{
    ASSERT_TRUE(rig_.watch.load());
    for (std::uint32_t i = 0; i < compose_test::kFullList; ++i) {
        ASSERT_TRUE(rig_.stations.add(fmStation(
            compose_test::kStationKhz + i * compose_test::kRasterKhz)));
    }

    EXPECT_LE(memberBytes(part_), compose_test::kStationsQuotaBytes);
}

/// Another task renders while the loop loads the list.
// uses-cert: stamp GOLD F6F6-8288-4FDE-7BC5
TEST_F(StationsHealthFixture, RendersWhileTheLoopLoads)
{
    std::thread loop([&] { static_cast<void>(rig_.watch.load()); });

    while (!rig_.watch.settled()) {
        static_cast<void>(part_.renderValue());
    }
    loop.join();

    EXPECT_TRUE(part_.renderValue().has_value());
}

/// Loads, writes and the stage of the restore.
// uses-cert: stamp GOLD C939-3394-965E-CFC9
TEST_F(ListeningHealthFixture, PlaybackShowsLoadWriteAndResume)
{
    EXPECT_EQ(playback_.name().text(), "playback");
    EXPECT_EQ(boot_test::textOf(playback_.renderValue()),
              R"({"load":"not_loaded","write":"none","resume":"waiting"})");
    ASSERT_TRUE(rig_.memory.load());
    rig_.board.analog_.on = true;
    resumeJob_.tick(at(compose_test::kChoiceAt));

    EXPECT_EQ(boot_test::textOf(playback_.renderValue()),
              R"({"load":"empty","write":"none","resume":"done"})");
    EXPECT_LE(memberBytes(playback_), compose_test::kPlaybackQuotaBytes);
}

/// The longest words stay in the quota.
// uses-cert: stamp GOLD B08C-6CDC-BA21-E519
TEST_F(ListeningHealthFixture, LongestPlaybackFitsTheQuota)
{
    rig_.kv.state().values[svc::StoreKey::Playback] = {
        compose_test::kMostSkipped};
    static_cast<void>(rig_.memory.load());

    EXPECT_LE(memberBytes(playback_), compose_test::kPlaybackQuotaBytes);
}

/// Source, standby and route, before and after the supply comes on.
// uses-cert: stamp GOLD 374D-03C9-458E-D756
TEST_F(ListeningHealthFixture, SourceShowsSourceStandbyAndRoute)
{
    EXPECT_EQ(source_.name().text(), "source");
    EXPECT_EQ(boot_test::textOf(source_.renderValue()),
              R"({"now":"fm","standby":false,"route":"pending"})");
    rig_.board.analog_.on = true;
    resumeJob_.tick(at(compose_test::kChoiceAt));
    syncJob_.tick(at(compose_test::kChoiceAt));
    ASSERT_TRUE(ledger_.enter());

    EXPECT_EQ(boot_test::textOf(source_.renderValue()),
              R"({"now":"fm","standby":true,"route":"routed"})");
    EXPECT_LE(memberBytes(source_), compose_test::kSourceQuotaBytes);
}
