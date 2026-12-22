// uses-cert: stamp-file GOLD CF0D-DE7D-734D-611B
/// @file
/// Tests of the start-up loads of the services.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "compose/services_boot.hpp"
#include "services_compose/compose_rig.hpp"
#include "svc/playback_constants.hpp"
#include "svc/station_constants.hpp"

namespace {

using compose::LoadOutcome;
using svc::PlaybackState;
using svc::StationListCondition;

/// The boot over the rig.
// uses-cert: stamp GOLD 499F-2102-C41E-1780
class ServicesBootFixture : public ::testing::Test {
protected:
    compose_test::StoreRig rig_;
    compose::ServicesBoot boot_{{rig_.watch, rig_.playback}};
};

}  // namespace

/// An empty radio loads everything and writes nothing.
// uses-cert: stamp GOLD 6C92-C335-CEC3-BF3F
TEST_F(ServicesBootFixture, EmptyStoresAreReadyWithoutAnyWrite)
{
    const compose::BootReport report = boot_.run();

    EXPECT_EQ(report.stations, LoadOutcome::Ready);
    EXPECT_EQ(report.playback, LoadOutcome::Ready);
    EXPECT_EQ(rig_.kv.values.state().writes, 0U);
}

/// Stations first (the migration asks before the store), playback after.
// uses-cert: stamp GOLD 5059-0789-E037-91E2
TEST_F(ServicesBootFixture, LoadsStationsThenPlayback)
{
    static_cast<void>(boot_.run());

    const std::vector<std::string> expected{
        svc::kStationsKey, svc::kStationsKey, svc::kPlaybackKey};
    EXPECT_EQ(rig_.kv.keys(), expected);
}

/// A list that cannot be read does not stop the playback state.
// uses-cert: stamp GOLD 77F5-623E-5483-C122
TEST_F(ServicesBootFixture, FailedStationsDoNotStopPlayback)
{
    rig_.kv.broken.insert(svc::kStationsKey);

    const compose::BootReport report = boot_.run();

    EXPECT_EQ(report.stations, LoadOutcome::Failed);
    EXPECT_EQ(report.playback, LoadOutcome::Ready);
    EXPECT_EQ(rig_.kv.keys().back(), svc::kPlaybackKey);
    EXPECT_EQ(rig_.kv.values.state().writes, 0U);
}

/// A damaged playback state leaves the defaults and is not written over.
// uses-cert: stamp GOLD 45E4-6F6A-28C3-44E8
TEST_F(ServicesBootFixture, CorruptPlaybackFailsAloneAndKeepsDefaults)
{
    rig_.kv.values.state().values[svc::kPlaybackKey] = {1};

    const compose::BootReport report = boot_.run();

    EXPECT_EQ(report.stations, LoadOutcome::Ready);
    EXPECT_EQ(report.playback, LoadOutcome::Failed);
    EXPECT_EQ(rig_.playback.current(), PlaybackState::defaults());
    EXPECT_EQ(rig_.kv.values.state().writes, 0U);
}
