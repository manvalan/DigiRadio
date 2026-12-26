// uses-cert: stamp-file GOLD 722E-F7AC-290A-CD7B
/// @file
/// POST /api/analog/on, off, auto/on and auto/off.

#include <gtest/gtest.h>

#include <array>

#include "api/analog_endpoints.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "gate_rig.hpp"
#include "power/analog_control.hpp"

namespace {

using api::AnalogSwitch;
using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using platform::PlatformError;

constexpr char kOnBody[] = R"({"status":"on"})";
constexpr char kOffBody[] = R"({"status":"off"})";

/// The answer each error of a port must get.
// uses-cert: stamp GOLD 7FF7-8A69-B5EA-44C9
struct ErrorRow {
    PlatformError error;
    HttpStatus status;
    const char* body;
};

constexpr char kPinBody[] = R"({"status":"error","reason":"pin_error"})";

constexpr auto kErrorRows = std::to_array<ErrorRow>({
    {PlatformError::Denied, HttpStatus::Forbidden,
     R"({"status":"error","reason":"forbidden"})"},
    {PlatformError::OtaInProgress, HttpStatus::Conflict,
     R"({"status":"error","reason":"ota_in_progress"})"},
    {PlatformError::NotPowered, HttpStatus::Conflict,
     R"({"status":"error","reason":"charge_not_safe"})"},
    {PlatformError::BatteryCritical, HttpStatus::Conflict,
     R"({"status":"error","reason":"battery_critical"})"},
    {PlatformError::RestartPending, HttpStatus::Conflict,
     R"({"status":"error","reason":"restart_pending"})"},
    {PlatformError::GaugeAbsent, HttpStatus::Conflict,
     R"({"status":"error","reason":"gauge_absent"})"},
    {PlatformError::Timeout, HttpStatus::InternalError, kPinBody},
    {PlatformError::Nack, HttpStatus::InternalError, kPinBody},
    {PlatformError::Busy, HttpStatus::InternalError, kPinBody},
    {PlatformError::BadArgument, HttpStatus::InternalError, kPinBody},
    {PlatformError::Driver, HttpStatus::InternalError, kPinBody},
    {PlatformError::WrongDevice, HttpStatus::InternalError, kPinBody},
    {PlatformError::ChargerNotIdentified, HttpStatus::InternalError,
     kPinBody},
});

/// The fakes behind the four endpoints.
// uses-cert: stamp GOLD DB39-A4A4-676F-1326
struct Fakes {
    commands::CommandDispatcher dispatcher;
    api_test::FakeAnalogSwitch control;
    api_test::FakeAutoStore store;
    api_test::FakeClock clock;
    api_test::FakeCommandGate gate;
};

/// The four endpoints of the analog routes.
// uses-cert: stamp GOLD 24DF-0217-0187-E615
struct Endpoints {
    // uses-cert: stamp GOLD AEDD-C8A2-4A2F-EFFE
    explicit Endpoints(Fakes& fakes)
        : power{fakes.dispatcher, fakes.control, fakes.clock, fakes.gate},
          autos{fakes.dispatcher, fakes.store, fakes.gate}
    {
    }

    api::AnalogPowerPorts power;
    api::AnalogAutoPorts autos;
    api::AnalogPowerEndpoint on{power, AnalogSwitch::On};
    api::AnalogPowerEndpoint off{power, AnalogSwitch::Off};
    api::AnalogAutoEndpoint autoOn{autos, AnalogSwitch::On};
    api::AnalogAutoEndpoint autoOff{autos, AnalogSwitch::Off};
};

// uses-cert: stamp GOLD 40D8-6A87-CA9D-305D
class AnalogEndpointTest : public ::testing::Test {
protected:
    Fakes fakes;
    Endpoints routes{fakes};

    // uses-cert: stamp GOLD D16A-188C-3634-D5F6
    static boot::HttpResponse post(boot::IEndpoint& endpoint,
                                   const std::string& body = std::string())
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }

    // uses-cert: stamp GOLD 037D-839F-3AA5-9D2D
    auto all()
    {
        return std::to_array<boot::IEndpoint*>(
            {&routes.on, &routes.off, &routes.autoOn, &routes.autoOff});
    }

    /// Nothing was switched or stored.
    // uses-cert: stamp GOLD 3869-AACA-BB2A-7B07
    void expectUntouched() const
    {
        EXPECT_EQ(fakes.control.calls.ons, 0U);
        EXPECT_EQ(fakes.control.calls.offs, 0U);
        EXPECT_EQ(fakes.store.writes, 0U);
    }
};

// uses-cert: stamp GOLD A281-F19F-8F51-FBFD
TEST_F(AnalogEndpointTest, OnPowersTheDomainAtTheClockReadingOverHttp)
{
    fakes.clock.uptimeMs = api_test::kCommandAtMs;

    const auto response = post(routes.on);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kOnBody);
    EXPECT_EQ(fakes.control.calls.ons, 1U);
    EXPECT_EQ(fakes.control.calls.onAtMs, api_test::kCommandAtMs);
    EXPECT_EQ(fakes.control.calls.source, platform::CommandSource::Http);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogOn);
}

// uses-cert: stamp GOLD 53C3-96A4-7851-AF5A
TEST_F(AnalogEndpointTest, OffPowersTheDomainDown)
{
    const auto response = post(routes.off);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kOffBody);
    EXPECT_EQ(fakes.control.calls.offs, 1U);
    EXPECT_EQ(fakes.control.calls.ons, 0U);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogOff);
}

// uses-cert: stamp GOLD 86C6-7F04-4941-BFFE
TEST_F(AnalogEndpointTest, AutoOnStoresThePreferenceAndSwitchesNothing)
{
    const auto response = post(routes.autoOn);

    EXPECT_EQ(response.body, kOnBody);
    EXPECT_EQ(fakes.store.value, power::AutoPreference::On);
    EXPECT_EQ(fakes.control.calls.ons, 0U);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogAutoOn);
}

// uses-cert: stamp GOLD 99EA-5FBF-B14E-C70E
TEST_F(AnalogEndpointTest, AutoOffStoresThePreference)
{
    fakes.store.value = power::AutoPreference::On;

    const auto response = post(routes.autoOff);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kOffBody);
    EXPECT_EQ(fakes.store.value, power::AutoPreference::Off);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogAutoOff);
}

// uses-cert: stamp GOLD B61C-9ED1-A004-EC78
TEST_F(AnalogEndpointTest, TheBodyIsNotRead)
{
    EXPECT_EQ(post(routes.on, "not json").body, kOnBody);
}

// uses-cert: stamp GOLD 7AB3-B0D8-D9E6-556C
TEST_F(AnalogEndpointTest, EveryErrorOfTheControlHasItsAnswer)
{
    for (const ErrorRow& row : kErrorRows) {
        fakes.control.failure = row.error;

        const auto response = post(routes.on);

        EXPECT_EQ(response.status, row.status) << response.body;
        EXPECT_EQ(response.body, row.body);
    }
}

// uses-cert: stamp GOLD 1410-69D7-0FFD-74B0
TEST_F(AnalogEndpointTest, EveryErrorOfTheStoreHasItsAnswer)
{
    for (const ErrorRow& row : kErrorRows) {
        fakes.store.failure = row.error;

        const auto response = post(routes.autoOn);

        EXPECT_EQ(response.status, row.status) << response.body;
        EXPECT_EQ(response.body, row.body);
    }
}

// uses-cert: stamp GOLD CB97-E62D-335C-FB93
TEST_F(AnalogEndpointTest, ARefusedCommandReachesNoPort)
{
    fakes.gate.answer = commands::Verdict::Denied;

    for (boot::IEndpoint* endpoint : all()) {
        api_test::expectForbidden(post(*endpoint));
    }
    expectUntouched();
}

// uses-cert: stamp GOLD 2F20-1E8E-EAFF-63C8
TEST_F(AnalogEndpointTest, GetAndPutAreNotServed)
{
    for (boot::IEndpoint* endpoint : all()) {
        api_test::expectNotServed(*endpoint, HttpMethod::Get);
        api_test::expectNotServed(*endpoint, HttpMethod::Put);
    }
    expectUntouched();
}

}  // namespace

// The whole chain: route, control, gate. A restart is pending, so the
// domain stays off and the client is told why.
// uses-cert: stamp GOLD EC95-9E02-4D9D-A393
TEST_F(AnalogEndpointTest, OnWithARestartPendingIsAConflict)
{
    platform_test::FakePowerDomain domain;
    domain.restart.value = core::RestartPending::Yes;
    power::BootPresetLatch latch;
    power::BatteryLatch battery;
    power::AnalogControl control{
        domain.gate, power::ChargeSafety::fromBoot(power::StartupReport{}),
        {fakes.store, latch, battery}};
    api::AnalogPowerPorts ports{fakes.dispatcher, control, fakes.clock,
                                fakes.gate};
    api::AnalogPowerEndpoint on{ports, AnalogSwitch::On};

    const auto response = post(on);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"restart_pending"})");
    EXPECT_TRUE(domain.enable.calls().empty());
}
