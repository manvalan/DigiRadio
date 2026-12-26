// uses-cert: stamp-file GOLD 0D97-FFA1-921B-C75E
/// @file
/// Two PUTs of /api/alarms at once: the check of the revision and the save
/// are one step (test of Verifica 3 on PR 335).

#include <gtest/gtest.h>

#include <string>
#include <thread>

#include "alarm_table_test_constants.hpp"
#include "api/alarm_table_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_alarm_store.hpp"
#include "fake_analog_ports.hpp"
#include "fake_clock_view.hpp"
#include "fake_station_store.hpp"

namespace {

using alarm_api_test::kSlowSave;
using boot::HttpMethod;
using boot::HttpStatus;

/// A gate that lets every command pass and keeps nothing, so that two
/// tasks may ask it at once; the recording fake gate may not.
// uses-cert: stamp GOLD C7A7-6F98-CB37-53CA
class OpenGate final : public api::ICommandGate {
public:
    // uses-cert: stamp GOLD BA15-5067-5C4E-0679
    [[nodiscard]] commands::Verdict verdict(
        commands::CommandId /*id*/) const override
    {
        return commands::Verdict::Allowed;
    }
};

/// The route over a store whose saves are slow.
// uses-cert: stamp GOLD 43E2-5F9A-8AFC-99EE
struct SlowBench {
    // uses-cert: stamp GOLD 5990-2896-22CA-E798
    SlowBench()
    {
        alarms.duringSave = [] { std::this_thread::sleep_for(kSlowSave); };
    }

    /// A PUT of an empty table naming revision 0.
    // uses-cert: stamp GOLD 6D96-9E52-A729-5F53
    HttpStatus putAtZero()
    {
        return endpoint
            .handle(api_test::requestOf(
                HttpMethod::Put, std::string{R"({"revision":0,"alarms":[]})"}))
            .status;
    }

    api_test::FakeAlarmStore alarms;
    api_test::FakeStationStore stations;
    api_test::FakeClockView clock;
    api_test::FakeClock uptime;
    OpenGate gate;
    api::AlarmTableEndpoint endpoint{{alarms, stations, clock, uptime}, gate};
};

}  // namespace

// Without the lock both PUTs save; with it one saves and the other is 409.
// uses-cert: stamp GOLD A3B0-FF34-0797-45A3
TEST(AlarmTableRace, TwoPutsOfTheSameRevisionSaveOnce)
{
    SlowBench bench;
    HttpStatus first{};
    HttpStatus second{};

    std::thread one([&] { first = bench.putAtZero(); });
    std::thread two([&] { second = bench.putAtZero(); });
    one.join();
    two.join();

    EXPECT_EQ(bench.alarms.writes, 1U);
    EXPECT_NE(first, second);
    EXPECT_TRUE(first == HttpStatus::Conflict
                || second == HttpStatus::Conflict);
}
