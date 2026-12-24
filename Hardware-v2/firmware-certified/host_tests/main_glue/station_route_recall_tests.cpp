// uses-cert: stamp-file GOLD 1AE2-E5AD-2B66-E0B0
/// @file
/// POST /api/stations/tune as main/ composes it: the radio is tuned and the
/// station is the one the next power-on resumes.

#include <optional>

#include <gtest/gtest.h>

#include "core/monotonic_clock.hpp"
#include "net_api/endpoint_test_support.hpp"
#include "net_api/fake_listen_start.hpp"
#include "net_api/fake_station_reset.hpp"
#include "net_api/fake_station_store.hpp"
#include "net_api/fake_tuner_control.hpp"
#include "net_api/station_test_values.hpp"
#include "services/fake_key_value_store.hpp"
#include "services_compose/compose_test_constants.hpp"
#include "station_routes.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace {

/// A clock of the board that shows what the test sets.
// uses-cert: stamp GOLD C408-80A4-2038-A82E
class SetClock final : public core::IMonotonicClock {
public:
    core::Instant<core::ms> shown{compose_test::kAtBoot};

    // uses-cert: stamp GOLD 4940-FF41-8740-C139
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return shown;
    }
};

/// What the routes reach besides the memory, faked.
// uses-cert: stamp GOLD 0D44-0C70-5656-74B3
struct Fakes {
    api_test::FakeStationStore stations;
    api_test::FakeStationReset reset;
    api_test::FakeTunerControl tuner;
    api_test::FakeCommandGate gate;
};

/// The station routes over fakes and the real playback memory.
// uses-cert: stamp GOLD 8C2E-9CDD-0047-9B41
class StationRouteRecallTest : public ::testing::Test {
protected:
    Fakes fakes;
    station_test::FakeKeyValueStore nvs;
    svc_shell::LockedPlaybackMemory playback{nvs};
    SetClock clock;
    api_test::ListenWorld listen;
    firmware::StationRoutes routes{
        firmware::StationPorts{fakes.stations, fakes.reset, fakes.tuner,
                               playback, clock},
        fakes.gate, listen.ports};

    // uses-cert: stamp GOLD 2B69-E50C-DAF7-1433
    void SetUp() override
    {
        fakes.stations.stations = {api_test::jazzStation(),
                             api_test::bbcStation()};
        clock.shown = core::Instant<core::ms>{compose_test::kChoiceAt};
    }

    // uses-cert: stamp GOLD 90C6-DB1B-85EE-C341
    boot::HttpStatus recallSecond()
    {
        const auto request = api_test::requestOf(boot::HttpMethod::Post,
                                                 R"({"index":1})");
        return routes.recall.tune.handle(request).status;
    }

    /// Lets the loop write at an instant.
    // uses-cert: stamp GOLD A223-DABE-A835-2BCB
    void tickAt(core::Delay<core::ms> instant)
    {
        EXPECT_TRUE(playback.tick(core::Instant<core::ms>{instant}));
    }
};

// NOLINTNEXTLINE
// uses-cert: stamp GOLD 89B2-D672-D2D9-22CE
TEST_F(StationRouteRecallTest, TunesAndPlaysTheSavedStation)
{
    EXPECT_EQ(recallSecond(), boot::HttpStatus::Ok);

    ASSERT_TRUE(fakes.tuner.calls.tune.has_value());
    ASSERT_TRUE(fakes.tuner.calls.play.has_value());
    EXPECT_EQ(fakes.tuner.calls.play->serviceId, api_test::kBbcService);
}

// NOLINTNEXTLINE
// uses-cert: stamp GOLD 4DD6-6C94-B89C-94CC
TEST_F(StationRouteRecallTest, TheStationIsResumedAfterARestart)
{
    EXPECT_EQ(recallSecond(), boot::HttpStatus::Ok);
    tickAt(compose_test::kWriteDue);

    svc_shell::LockedPlaybackMemory restarted(nvs);
    ASSERT_TRUE(restarted.load().has_value());
    EXPECT_EQ(restarted.current().lastStation(),
              api_test::bbcStation().tuneTarget());
}

/// The choice is dated by the clock of the board, so it is not written
/// before it has been quiet.
// NOLINTNEXTLINE
// uses-cert: stamp GOLD 162D-E5BC-8DAB-4E5B
TEST_F(StationRouteRecallTest, DatesTheChoiceWithTheClockOfTheBoard)
{
    EXPECT_EQ(recallSecond(), boot::HttpStatus::Ok);

    tickAt(compose_test::kTooEarlyToWrite);
    EXPECT_EQ(nvs.state().writes, 0U);
    tickAt(compose_test::kWriteDue);
    EXPECT_EQ(nvs.state().writes, 1U);
}

}  // namespace
